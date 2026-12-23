#include "noteDetector.hpp"

#include "bs_assert.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <limits>
#include <numbers>
#include <utility>

#ifdef STAFF_AUDIO_DEBUG
#include <format>
#include <iostream>
#endif

namespace
{

constexpr std::size_t WINDOW_SAMPLES = NoteDetector::WINDOW_SAMPLES;
constexpr auto SAMPLE_RATE_HZ = static_cast<double>(NoteDetector::SAMPLE_RATE);

constexpr double SILENCE_POWER_THRESHOLD = 1000.0;
constexpr double MIN_NOTE_POWER = 1000.0;
constexpr double MIN_NOTE_RATIO = 1.1;

// The detector works on a semitone grid ("bins") that starts at A1.
constexpr double LOWEST_FREQUENCY = 55.0;
constexpr int OPEN_LOW_E_BIN = 7;
constexpr int DETECTED_OCTAVE_SPAN = 5;
constexpr int DETECTED_BIN_COUNT = SEMITONES * DETECTED_OCTAVE_SPAN;
constexpr int MAX_HARMONIC_OFFSET = 24 + 4; // 5 * frequency
constexpr int ANALYSED_BIN_COUNT = DETECTED_BIN_COUNT + MAX_HARMONIC_OFFSET;

constexpr double MIN_CHORD_NOTE_POWER = 250.0;
constexpr double CHORD_NOTE_RELATIVE_THRESHOLD = 0.05;
constexpr double EXTRA_NOTE_RELATIVE_THRESHOLD = 0.25;
constexpr int CHORD_STABLE_FRAMES = 3;
constexpr std::size_t MAX_REPORTED_EXTRA_NOTES = 4;

// Compensate for the Hann window's coherent gain so magnitudes keep the same
// scale as an unwindowed Goertzel measure.
constexpr double NORMALISATION_SQ =
   32.0 / (static_cast<double>(WINDOW_SAMPLES) * static_cast<double>(WINDOW_SAMPLES));

template <typename T>
using BinArray = std::array<T, ANALYSED_BIN_COUNT>;

struct AnalysisPlan
{
   std::array<double, WINDOW_SAMPLES> window;
   BinArray<double> coefficients;
   BinArray<double> sines;
   BinArray<double> cosines;
};

double binFrequency(int bin)
{
   return LOWEST_FREQUENCY * std::pow(2.0, static_cast<double>(bin) / SEMITONES);
}

const AnalysisPlan& analysisPlan()
{
   static const AnalysisPlan plan = [] {
      AnalysisPlan result{};
      for (std::size_t i = 0; i < WINDOW_SAMPLES; ++i)
      {
         const double phase = 2.0 * std::numbers::pi * static_cast<double>(i)
            / static_cast<double>(WINDOW_SAMPLES - 1);
         result.window.at(i) = (1.0 - std::cos(phase)) / 2.0;
      }

      for (int bin = 0; bin < ANALYSED_BIN_COUNT; ++bin)
      {
         const double omega = 2.0 * std::numbers::pi * binFrequency(bin) / SAMPLE_RATE_HZ;
         result.coefficients.at(bin) = 2.0 * std::cos(omega);
         result.sines.at(bin) = std::sin(omega);
         result.cosines.at(bin) = std::cos(omega);
      }
      return result;
   }();
   return plan;
}

// Returns the mean raw signal power while writing the windowed samples.
double prepareSamples(std::span<const std::int16_t> samples, std::span<double> windowed)
{
   const auto& window = analysisPlan().window;
   double sum = 0.0;
   for (std::size_t i = 0; i < samples.size(); ++i)
   {
      const auto sample = static_cast<double>(samples[i]);
      sum += sample * sample;
      windowed[i] = sample * window[i];
   }
   return sum / static_cast<double>(samples.size());
}

BinArray<double> measurePowers(std::span<const double> samples)
{
   const auto& plan = analysisPlan();
   const auto& coefficients = plan.coefficients;

   // Run every Goertzel filter across the samples together. The filters are
   // independent, so the inner loop vectorises across bins instead of running
   // one scalar recurrence per bin over the whole window.
   BinArray<double> previous{};
   BinArray<double> previous2{};
   for (const double sample : samples)
   {
      for (int bin = 0; bin < ANALYSED_BIN_COUNT; ++bin)
      {
         const double current =
            (coefficients.at(bin) * previous.at(bin)) - previous2.at(bin) + sample;
         previous2.at(bin) = previous.at(bin);
         previous.at(bin) = current;
      }
   }

   BinArray<double> powers{};
   for (int bin = 0; bin < ANALYSED_BIN_COUNT; ++bin)
   {
      const double real = previous.at(bin) - (previous2.at(bin) * plan.cosines.at(bin));
      const double imag = previous2.at(bin) * plan.sines.at(bin);
      powers.at(bin) = std::sqrt(NORMALISATION_SQ * ((real * real) + (imag * imag)));
   }
   return powers;
}

double powerAt(const BinArray<double>& powers, int bin)
{
   return bin >= 0 and bin < ANALYSED_BIN_COUNT ? powers.at(bin) : 0.0;
}

int binOfNote(NoteOctave note)
{
   return noteOctaveIndex(note) + OPEN_LOW_E_BIN;
}

NoteOctave noteOfBin(int bin)
{
   return noteAtIndex(bin - OPEN_LOW_E_BIN, chromaticNote(bin % SEMITONES));
}

// Scores a candidate note with its harmonic series, favouring lower harmonics
// so octave duplicates do not tie, and subtracting likely sub-harmonics so a
// harmonic of a lower note does not win for a higher note.
double scoreNote(const BinArray<double>& powers, int bin)
{
   struct Harmonic
   {
      int offset;
      double weight;
   };
   constexpr std::array<Harmonic, 5> HARMONICS = {{
      {0, 1.4},      // 1 * frequency
      {12, 1.1},     // 2 * frequency
      {12 + 7, 0.9}, // 3 * frequency
      {24, 0.8},     // 4 * frequency
      {24 + 4, 0.7}, // 5 * frequency
   }};

   double score = 0.0;
   for (const Harmonic& harmonic : HARMONICS)
   {
      score += harmonic.weight * powerAt(powers, bin + harmonic.offset);
      if (harmonic.offset > 0)
      {
         score -= powerAt(powers, bin - harmonic.offset);
      }
   }
   return score;
}

std::optional<NoteOctave> detectSingleNote(const BinArray<double>& powers)
{
   int best_bin = 0;
   double best = -std::numeric_limits<double>::infinity();
   double second_best = best;
   for (int bin = 0; bin < DETECTED_BIN_COUNT; ++bin)
   {
      const double score = scoreNote(powers, bin);
      if (score > best)
      {
         second_best = std::exchange(best, score);
         best_bin = bin;
      }
      else
      {
         second_best = std::max(second_best, score);
      }
   }

   const NoteOctave note = noteOfBin(best_bin);
   const bool clear_winner = second_best <= 0.0 or best / second_best >= MIN_NOTE_RATIO;
   const bool accepted = best >= MIN_NOTE_POWER and clear_winner;

#ifdef STAFF_AUDIO_DEBUG
   std::clog << std::format(
      "{} note {}{}, score {:.1f}, second best {:.1f}\n",
      accepted ? "Accepted" : "Rejected",
      noteName(note.note),
      note.octave,
      best,
      second_best);
#endif

   return accepted ? std::optional{note} : std::nullopt;
}

// Partials of a guitar note whose equal-tempered bin is close to the harmonic
// frequency, with their approximate strength relative to the fundamental. The
// 3rd harmonic is tuned on the recordings in tests/samples: a higher weight
// misses chords with a note a twelfth above another, a lower one accepts more
// wrong notes there. The highest two are too weak to be worth subtracting.
struct Partial
{
   int offset;
   double weight;
};
constexpr std::array<Partial, 9> CHORD_PARTIALS = {{
   {12, 0.45}, // 2nd harmonic
   {19, 0.20}, // 3rd harmonic
   {24, 0.22}, // 4th harmonic
   {28, 0.15}, // 5th harmonic
   {31, 0.10}, // 6th harmonic
   {34, 0.08}, // 7th harmonic
   {36, 0.06}, // 8th harmonic
   {38, 0.0},  // 9th harmonic
   {40, 0.0},  // 10th harmonic
}};

const Partial* findPartial(int bin, int fundamental_bin)
{
   const auto it =
      std::ranges::find(CHORD_PARTIALS, bin - fundamental_bin, &Partial::offset);
   return it != CHORD_PARTIALS.end() ? &*it : nullptr;
}

// The fraction of a note's power that the Hann window spreads to another bin.
// Low semitones are only about one DFT bin apart, so this reaches 0.39 there.
double windowLeakage(int from_bin, int to_bin)
{
   const double distance = std::abs(binFrequency(from_bin) - binFrequency(to_bin))
      * static_cast<double>(WINDOW_SAMPLES) / SAMPLE_RATE_HZ;
   if (distance < 1e-9)
   {
      return 1.0;
   }
   if (std::abs(distance - 1.0) < 1e-9)
   {
      return 0.5;
   }
   const double angle = std::numbers::pi * distance;
   return std::abs(std::sin(angle) / (angle * (1.0 - (distance * distance))));
}

std::vector<NoteOctave> matchTargetNotes(
   const BinArray<double>& powers,
   std::span<const NoteOctave> target,
   double strongest_fundamental)
{
   const double threshold = std::max(
      MIN_CHORD_NOTE_POWER, strongest_fundamental * CHORD_NOTE_RELATIVE_THRESHOLD);

   std::vector<NoteOctave> matched;
   for (const NoteOctave& note : target)
   {
      const int bin = binOfNote(note);
      const double direct = powerAt(powers, bin);

      // The note must not be explained by harmonics of the other target notes.
      double evidence = direct;
      for (const NoteOctave& other : target)
      {
         const int other_bin = binOfNote(other);
         if (const Partial* partial = findPartial(bin, other_bin))
         {
            evidence -= powerAt(powers, other_bin) * partial->weight;
         }
      }

      if (direct > threshold and evidence > threshold * 0.5)
      {
         matched.push_back(note);
      }
   }
   return matched;
}

// Finds strong fundamentals that the target notes do not explain.
std::vector<NoteOctave> findExtraNotes(
   const BinArray<double>& powers,
   std::span<const NoteOctave> target,
   double strongest_fundamental)
{
   struct Candidate
   {
      double power;
      int bin;
   };
   const double threshold = std::max(
      MIN_CHORD_NOTE_POWER, strongest_fundamental * EXTRA_NOTE_RELATIVE_THRESHOLD);

   std::vector<Candidate> candidates;
   for (int bin = 0; bin < DETECTED_BIN_COUNT; ++bin)
   {
      const bool explained = std::ranges::any_of(target, [&](NoteOctave note) {
         const int target_bin = binOfNote(note);
         return bin == target_bin or findPartial(bin, target_bin) != nullptr;
      });
      if (explained)
      {
         continue;
      }

      const double power = powerAt(powers, bin);
      double unexplained = power;
      for (const NoteOctave& note : target)
      {
         const int target_bin = binOfNote(note);
         unexplained -= powerAt(powers, target_bin) * windowLeakage(target_bin, bin);
      }
      if (unexplained > threshold)
      {
         candidates.push_back({.power = power, .bin = bin});
      }
   }

   std::ranges::sort(candidates, std::ranges::greater{}, &Candidate::power);
   if (candidates.size() > MAX_REPORTED_EXTRA_NOTES)
   {
      candidates.resize(MAX_REPORTED_EXTRA_NOTES);
   }

   std::vector<NoteOctave> extras;
   extras.reserve(candidates.size());
   for (const Candidate& candidate : candidates)
   {
      extras.push_back(noteOfBin(candidate.bin));
   }
   return extras;
}

std::vector<NoteOctave> detectChord(
   const BinArray<double>& powers,
   std::span<const NoteOctave> target)
{
   double strongest_fundamental = 0.0;
   for (const NoteOctave& note : target)
   {
      strongest_fundamental =
         std::max(strongest_fundamental, powerAt(powers, binOfNote(note)));
   }

   std::vector<NoteOctave> detected =
      matchTargetNotes(powers, target, strongest_fundamental);
   detected.append_range(findExtraNotes(powers, target, strongest_fundamental));

#ifdef STAFF_AUDIO_DEBUG
   std::clog << std::format("Chord of {} notes, detected:", target.size());
   for (const NoteOctave& note : detected)
   {
      std::clog << std::format(" {}{}", noteName(note.note), note.octave);
   }
   std::clog << '\n';
#endif

   return detected;
}

// Measures how fast the note's phase drifts from the equal-tempered pitch,
// averaged over short overlapping frames.
float measureCents(std::span<const std::int16_t> samples, NoteOctave note)
{
   constexpr double PERIODS_PER_FRAME = 12.0;
   const double frequency = binFrequency(binOfNote(note));
   const double omega = 2.0 * std::numbers::pi * frequency / SAMPLE_RATE_HZ;
   const auto frame_size =
      static_cast<std::size_t>(PERIODS_PER_FRAME * SAMPLE_RATE_HZ / frequency);
   const std::size_t hop = frame_size / 3;

   std::complex<double> previous;
   std::complex<double> drift;
   for (std::size_t start = 0; start + frame_size <= samples.size(); start += hop)
   {
      std::complex<double> sum;
      for (std::size_t i = 0; i < frame_size; ++i)
      {
         const double phase = 2.0 * std::numbers::pi * static_cast<double>(i)
            / static_cast<double>(frame_size - 1);
         sum += std::polar(
            samples[start + i] * (1.0 - std::cos(phase)),
            -omega * static_cast<double>(start + i));
      }
      drift += sum * std::conj(previous);
      previous = sum;
   }
   const double relative_offset = std::arg(drift) / (static_cast<double>(hop) * omega);
   return static_cast<float>(100.0 * SEMITONES * std::log2(1.0 + relative_offset));
}

float measureLevel(double signal_power)
{
   constexpr double QUIET_DECIBELS = -55.0;
   constexpr double LOUD_DECIBELS = -12.0;
   constexpr double FULL_SCALE = 32768.0;
   const double decibels = 10.0 * std::log10(signal_power / (FULL_SCALE * FULL_SCALE));
   return static_cast<float>(std::clamp(
      (decibels - QUIET_DECIBELS) / (LOUD_DECIBELS - QUIET_DECIBELS), 0.0, 1.0));
}

} // namespace

NoteDetector::NoteDetector()
   : m_windowed_samples(WINDOW_SAMPLES, 0.0)
{
}

Detection NoteDetector::analyse(
   std::span<const std::int16_t> window,
   std::span<const NoteOctave> target)
{
   bs_assert(window.size() == WINDOW_SAMPLES, "Unexpected analysis window size");

   const double signal_power = prepareSamples(window, m_windowed_samples);
   if (signal_power < SILENCE_POWER_THRESHOLD)
   {
      reset();
      return {};
   }

   const BinArray<double> powers = measurePowers(m_windowed_samples);
   const std::optional<NoteOctave> single = detectSingleNote(powers);

   Detection detection;
   detection.level = measureLevel(signal_power);
   if (single.has_value())
   {
      detection.cents = measureCents(window, *single);
      const double power = powerAt(powers, binOfNote(*single));
      if (findExtraNotes(powers, std::array{*single}, power).empty())
      {
         detection.lone_note = single;
      }
   }

   if (target.size() > 1)
   {
      detection.notes = stabiliseChord(detectChord(powers, target));
      return detection;
   }
   reset();
   if (single.has_value())
   {
      detection.notes = {*single};
   }
   return detection;
}

void NoteDetector::reset()
{
   m_pending_chord.clear();
   m_pending_chord_frames = 0;
}

std::vector<NoteOctave> NoteDetector::stabiliseChord(std::vector<NoteOctave> detected)
{
   if (detected.empty())
   {
      reset();
      return {};
   }
   if (pitchSet(detected) != pitchSet(m_pending_chord))
   {
      m_pending_chord_frames = 0;
   }
   m_pending_chord = std::move(detected);
   ++m_pending_chord_frames;
   return m_pending_chord_frames >= CHORD_STABLE_FRAMES ? m_pending_chord
                                                        : std::vector<NoteOctave>{};
}
