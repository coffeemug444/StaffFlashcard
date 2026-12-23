#include "audioProcessor.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <limits>
#include <numbers>
#include <span>
#include <utility>
#include <vector>

#ifdef STAFF_AUDIO_DEBUG
#include <format>
#include <iostream>
#endif

namespace
{

constexpr std::size_t SAMPLE_RATE = 44100;
constexpr std::size_t PROCESSES_PER_SECOND = 20;
constexpr std::size_t HOP_SAMPLES = SAMPLE_RATE / PROCESSES_PER_SECOND; // 50 ms
constexpr std::size_t WINDOW_SAMPLES = SAMPLE_RATE / 4;                 // 250 ms
constexpr double SAMPLE_RATE_HZ = 44100.0;

constexpr double SILENCE_POWER_THRESHOLD = 1000.0;
constexpr double MIN_NOTE_POWER = 1000.0;
constexpr double MIN_NOTE_RATIO = 1.1;
constexpr double LOWEST_FREQUENCY = 55.0; // A1
constexpr int NOTE_BIN_COUNT = 12;
constexpr int DETECTED_OCTAVE_SPAN = 5;
constexpr int DETECTED_NOTE_COUNT = NOTE_BIN_COUNT * DETECTED_OCTAVE_SPAN;
constexpr int MAX_HARMONIC_OFFSET = 24 + 4; // 5 * frequency
constexpr int ANALYSED_NOTE_COUNT = DETECTED_NOTE_COUNT + MAX_HARMONIC_OFFSET;

constexpr double MIN_CHORD_NOTE_POWER = 250.0;
constexpr double CHORD_NOTE_RELATIVE_THRESHOLD = 0.05;
constexpr double EXTRA_NOTE_RELATIVE_THRESHOLD = 0.25;
constexpr int CHORD_STABLE_FRAMES = 3;
constexpr int MAX_REPORTED_EXTRA_NOTES = 4;

// Compensate for the Hann window's coherent gain so magnitudes keep the same
// scale as the previously unwindowed Goertzel measure.
constexpr double NORMALISATION_SQ =
   32.0 / (static_cast<double>(WINDOW_SAMPLES) * static_cast<double>(WINDOW_SAMPLES));

struct AnalysisPlan
{
   std::array<double, WINDOW_SAMPLES> window;
   std::array<double, ANALYSED_NOTE_COUNT> coefficients;
   std::array<double, ANALYSED_NOTE_COUNT> sines;
   std::array<double, ANALYSED_NOTE_COUNT> cosines;
};

const AnalysisPlan& analysisPlan()
{
   static const AnalysisPlan plan = [] {
      AnalysisPlan result{};
      for (std::size_t i = 0; i < WINDOW_SAMPLES; ++i)
      {
         double target_frequency = 2.0 * std::numbers::pi * static_cast<double>(i);
         result.window.at(i) =
            (1.0 - std::cos(target_frequency / static_cast<double>(WINDOW_SAMPLES - 1))) / 2.0;
      }

      for (int note = 0; note < ANALYSED_NOTE_COUNT; ++note)
      {
         const double frequency =
            LOWEST_FREQUENCY * std::pow(2.0, static_cast<double>(note) / NOTE_BIN_COUNT);
         const double omega = 2.0 * std::numbers::pi * frequency / SAMPLE_RATE_HZ;
         result.coefficients.at(note) = 2.0 * std::cos(omega);
         result.sines.at(note) = std::sin(omega);
         result.cosines.at(note) = std::cos(omega);
      }
      return result;
   }();
   return plan;
}

// Returns the mean raw signal power while writing the windowed samples.
double prepareSamples(std::span<const int16_t> samples, std::span<double> windowed)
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

std::array<double, ANALYSED_NOTE_COUNT> measureNotePowers(
   std::span<const double> samples)
{
   const auto& plan = analysisPlan();
   const auto& coefficients = plan.coefficients;

   // Run every filter across the samples together. The filters are independent,
   // so the inner loop vectorises across notes instead of running one scalar
   // recurrence per note over the whole window.
   std::array<double, ANALYSED_NOTE_COUNT> previous{};
   std::array<double, ANALYSED_NOTE_COUNT> previous2{};
   for (const double sample : samples)
   {
      for (int note = 0; note < ANALYSED_NOTE_COUNT; ++note)
      {
         const double current =
            (coefficients.at(note) * previous.at(note)) - previous2.at(note) + sample;
         previous2.at(note) = previous.at(note);
         previous.at(note) = current;
      }
   }

   std::array<double, ANALYSED_NOTE_COUNT> powers{};
   for (int note = 0; note < ANALYSED_NOTE_COUNT; ++note)
   {
      const double real = previous.at(note) - (previous2.at(note) * plan.cosines.at(note));
      const double imag = previous2.at(note) * plan.sines.at(note);
      powers.at(note) = std::sqrt(NORMALISATION_SQ * ((real * real) + (imag * imag)));
   }
   return powers;
}

// Scores each candidate note with its harmonic series, favouring lower
// harmonics so octave duplicates do not tie, and subtracting likely
// sub-harmonics so a harmonic of a lower note does not win for a higher note.
std::array<double, DETECTED_NOTE_COUNT> scoreNotes(
   const std::array<double, ANALYSED_NOTE_COUNT>& powers)
{
   constexpr std::array<double, 5> HARMONIC_WEIGHTS = {1.4, 1.1, 0.9, 0.8, 0.7};
   constexpr double SUBHARMONIC_WEIGHT = 1.0;

   auto powerAt = [&](int index) {
      if (index < 0 or index >= ANALYSED_NOTE_COUNT)
      {
         return 0.0;
      }
      return powers.at(static_cast<std::size_t>(index));
   };

   std::array<double, DETECTED_NOTE_COUNT> scores{};
   for (int note = 0; note < DETECTED_NOTE_COUNT; ++note)
   {
      const double base = powerAt(note);                // 1 * frequency
      const double octave = powerAt(note + 12);         // 2 * frequency
      const double harm1 = powerAt(note + 12 + 7);      // 3 * frequency
      const double double_octave = powerAt(note + 24);  // 4 * frequency
      const double harm2 = powerAt(note + 24 + 4);      // 5 * frequency
      const double sub_octave = powerAt(note - 12);     // (1/2) * frequency
      const double sub_harm1 = powerAt(note - 12 - 7);  // (1/3) * frequency
      const double sub_octave2 = powerAt(note - 24);    // (1/4) * frequency
      const double sub_harm2 = powerAt(note - 24 - 4);  // (1/5) * frequency

      scores.at(note) =
         (HARMONIC_WEIGHTS.at(0) * base)
         + (HARMONIC_WEIGHTS.at(1) * octave)
         + (HARMONIC_WEIGHTS.at(2) * harm1)
         + (HARMONIC_WEIGHTS.at(3) * double_octave)
         + (HARMONIC_WEIGHTS.at(4) * harm2)
         - SUBHARMONIC_WEIGHT
              * (sub_octave + sub_harm1 + sub_octave2 + sub_harm2);
   }
   return scores;
}

// Converts the detector's semitone grid (0 = A1 at 55 Hz) to the project's
// NoteOctave scheme, where low E (E0) is at index 7.
NoteOctave noteOctaveFromDetectorIndex(int note_index)
{
   const int wrapped = ((note_index % NOTE_BIN_COUNT) + NOTE_BIN_COUNT)
                       % NOTE_BIN_COUNT;
   const Note note = mapIndexToNote(wrapped);
   const int chromatic_offset = (wrapped + 5) % NOTE_BIN_COUNT;
   const int octave = (note_index - 7 - chromatic_offset) / NOTE_BIN_COUNT;
   return {note, octave};
}

// Detector index 0 is A1 (55 Hz); the project's absolute note index has E0 = 0.
int detectorIndexFromNote(NoteOctave note)
{
   return noteOctaveIndex(note) + 7;
}

double powerAt(const std::array<double, ANALYSED_NOTE_COUNT>& powers, int index)
{
   if (index < 0 or index >= ANALYSED_NOTE_COUNT)
   {
      return 0.0;
   }
   return powers.at(static_cast<std::size_t>(index));
}

double chordHarmonicWeight(int semitone_offset)
{
   // Approximate strength of a nylon-string guitar partial relative to the
   // fundamental. Only partials whose equal-tempered bin is close to the
   // harmonic frequency are used.
   switch (semitone_offset)
   {
   case 12: return 0.45;  // 2nd harmonic
   case 19: return 0.30;  // 3rd harmonic
   case 24: return 0.22;  // 4th harmonic
   case 28: return 0.15;  // 5th harmonic
   case 31: return 0.10;  // 6th harmonic
   case 34: return 0.08;  // 7th harmonic
   case 36: return 0.06;  // 8th harmonic
   default: return 0.0;
   }
}

bool isHarmonicOffsetOf(int index, int lower_index)
{
   const int offset = index - lower_index;
   return offset == 12 or offset == 19 or offset == 24 or offset == 28
      or offset == 31 or offset == 34 or offset == 36 or offset == 38
      or offset == 40;
}

bool sameNoteSet(
   const std::vector<NoteOctave>& first,
   const std::vector<NoteOctave>& second)
{
   if (first.size() != second.size())
   {
      return false;
   }
   auto indices = [](const std::vector<NoteOctave>& notes) {
      std::vector<int> out;
      out.reserve(notes.size());
      for (const NoteOctave& note : notes)
      {
         out.push_back(noteOctaveIndex(note));
      }
      std::ranges::sort(out);
      out.erase(std::unique(out.begin(), out.end()), out.end());
      return out;
   };
   return indices(first) == indices(second);
}

// Checks the known target chord against the measured spectrum. Each target
// fundamental must have evidence that is not merely a harmonic of a lower
// target note. Strong unexplained fundamentals are reported as extra notes.
std::vector<NoteOctave> detectChordNotes(
   const std::array<double, ANALYSED_NOTE_COUNT>& powers,
   const std::vector<NoteOctave>& target)
{
   if (target.empty())
   {
      return {};
   }

   std::vector<NoteOctave> sorted_target = target;
   std::ranges::sort(sorted_target, [](NoteOctave left, NoteOctave right) {
      return noteOctaveIndex(left) < noteOctaveIndex(right);
   });

   double strongest_fundamental = 0.0;
   for (const NoteOctave& note : sorted_target)
   {
      strongest_fundamental =
         std::max(strongest_fundamental, powerAt(powers, detectorIndexFromNote(note)));
   }

   const double note_threshold =
      std::max(MIN_CHORD_NOTE_POWER, strongest_fundamental * CHORD_NOTE_RELATIVE_THRESHOLD);

   std::vector<NoteOctave> matched;
   std::vector<int> target_indices;
   for (const NoteOctave& note : sorted_target)
   {
      const int index = detectorIndexFromNote(note);
      target_indices.push_back(index);
      const double direct = powerAt(powers, index);

      double contamination = 0.0;
      for (const NoteOctave& lower : sorted_target)
      {
         const int lower_index = detectorIndexFromNote(lower);
         if (lower_index >= index)
         {
            break;
         }
         contamination += powerAt(powers, lower_index)
            * chordHarmonicWeight(index - lower_index);
      }

      const double evidence = direct - contamination;
      if (direct > note_threshold and evidence > note_threshold * 0.5)
      {
         matched.push_back(note);
      }
   }

   struct ExtraCandidate
   {
      int power;
      NoteOctave note;
   };
   std::vector<ExtraCandidate> extra_candidates;
   const double extra_threshold =
      std::max(MIN_CHORD_NOTE_POWER, strongest_fundamental * EXTRA_NOTE_RELATIVE_THRESHOLD);

   for (int index = 0; index < DETECTED_NOTE_COUNT; ++index)
   {
      if (std::ranges::contains(target_indices, index))
      {
         continue;
      }
      bool harmonic_of_target = false;
      for (const int target_index : target_indices)
      {
         if (isHarmonicOffsetOf(index, target_index))
         {
            harmonic_of_target = true;
            break;
         }
      }
      if (harmonic_of_target)
      {
         continue;
      }
      const double power = powerAt(powers, index);
      if (power > extra_threshold)
      {
         extra_candidates.push_back(
            {static_cast<int>(power), noteOctaveFromDetectorIndex(index)});
      }
   }

   std::ranges::sort(extra_candidates, [](const ExtraCandidate& left, const ExtraCandidate& right) {
      return left.power > right.power;
   });
   if (extra_candidates.size() > MAX_REPORTED_EXTRA_NOTES)
   {
      extra_candidates.resize(MAX_REPORTED_EXTRA_NOTES);
   }

   std::vector<NoteOctave> result = std::move(matched);
   for (const ExtraCandidate& extra : extra_candidates)
   {
      result.push_back(extra.note);
   }
   return result;
}

} // namespace

AudioProcessor::AudioProcessor(NotesCallback on_notes_detected, TargetProvider target_provider)
   : m_on_notes_detected{std::move(on_notes_detected)}
   , m_target_provider{std::move(target_provider)}
   , m_samples(WINDOW_SAMPLES, 0.0)
{
   m_buffer.reserve(WINDOW_SAMPLES + HOP_SAMPLES);
}

AudioProcessor::~AudioProcessor()
{
   stop();
}

bool AudioProcessor::onProcessSamples(const int16_t* samples, std::size_t sample_count)
{
   m_buffer.insert(m_buffer.end(), samples, std::next(samples, sample_count));
   m_pending_samples += sample_count;

   if (m_buffer.size() < WINDOW_SAMPLES or m_pending_samples < HOP_SAMPLES)
   {
      return true;
   }
   m_pending_samples %= HOP_SAMPLES;

   const std::size_t excess = m_buffer.size() - WINDOW_SAMPLES;
   m_buffer.erase(
      m_buffer.begin(),
      std::next(m_buffer.begin(), static_cast<std::ptrdiff_t>(excess)));

   const std::span<const int16_t> chunk = std::span<const int16_t>{m_buffer};
   const double signal_power = prepareSamples(chunk, m_samples);
   if (signal_power < SILENCE_POWER_THRESHOLD)
   {
#ifdef STAFF_AUDIO_DEBUG
      std::clog << std::format("Skipping sample batch, power {:.1f} is too low\n", signal_power);
#endif
      m_pending_chord.clear();
      m_pending_chord_frames = 0;
      return true;
   }

#ifdef STAFF_AUDIO_DEBUG
   sf::Clock clock{};
   const auto start = clock.getElapsedTime().asMicroseconds();
#endif

   const auto note_powers = measureNotePowers(m_samples);

   const std::vector<NoteOctave> target =
      m_target_provider ? m_target_provider() : std::vector<NoteOctave>{};
   if (target.size() > 1)
   {
      const std::vector<NoteOctave> detected = detectChordNotes(note_powers, target);

#ifdef STAFF_AUDIO_DEBUG
      const auto elapsed = clock.getElapsedTime().asMicroseconds() - start;
      std::clog << std::format(
         "{}us, chord target {} notes, detected {} notes\n",
         elapsed,
         target.size(),
         detected.size());
      for (const NoteOctave& note : detected)
      {
         std::clog << std::format("  Detected: {}{}\n", format_as(note.note), note.octave);
      }
#endif

      if (detected.empty())
      {
         m_pending_chord.clear();
         m_pending_chord_frames = 0;
         return true;
      }
      if (sameNoteSet(detected, m_pending_chord))
      {
         ++m_pending_chord_frames;
      }
      else
      {
         m_pending_chord = detected;
         m_pending_chord_frames = 1;
      }
      if (m_pending_chord_frames >= CHORD_STABLE_FRAMES)
      {
         m_on_notes_detected(m_pending_chord);
      }
      return true;
   }

   m_pending_chord.clear();
   m_pending_chord_frames = 0;
   const auto scores = scoreNotes(note_powers);

#ifdef STAFF_AUDIO_DEBUG
   const auto elapsed = clock.getElapsedTime().asMicroseconds() - start;
   std::clog << std::format("{}us\n", elapsed);
#endif

   const auto best_note = std::ranges::max_element(scores);
   const double best_power = *best_note;
   const int note_index = static_cast<int>(std::ranges::distance(scores.begin(), best_note));

   std::array<double, DETECTED_NOTE_COUNT> sorted_scores = scores;
   std::ranges::sort(sorted_scores, std::greater<double>{});
   const double second_best_power = sorted_scores.at(1);
   const double ratio =
      second_best_power > 0.0
         ? best_power / second_best_power
         : std::numeric_limits<double>::infinity();

   const NoteOctave detected_note = noteOctaveFromDetectorIndex(note_index);

#ifdef STAFF_AUDIO_DEBUG
   const bool note_is_checkable = best_power > MIN_NOTE_POWER and ratio > MIN_NOTE_RATIO;
   std::clog << std::format(
      "{} note: {}{}, power: {}, ratio: {:.2f}\n",
      note_is_checkable ? "Accepted" : "Rejected",
      format_as(detected_note.note),
      detected_note.octave,
      best_power,
      ratio);
#endif

   if (best_power < MIN_NOTE_POWER or ratio < MIN_NOTE_RATIO)
   {
      return true;
   }

   m_on_notes_detected({detected_note});
   return true;
}
