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

// #define DEBUG

#ifdef DEBUG
#include <fmt/color.h>
#include <fmt/core.h>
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

} // namespace

AudioProcessor::AudioProcessor(std::function<void(NoteOctave)> on_note_guessed)
   : m_on_note_guessed{std::move(on_note_guessed)}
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
#ifdef DEBUG
      fmt::println("Skipping sample batch, power {:.1f} is too low", signal_power);
#endif
      return true;
   }

#ifdef DEBUG
   sf::Clock clock{};
   const auto start = clock.getElapsedTime().asMicroseconds();
#endif

   const auto note_powers = measureNotePowers(m_samples);
   const auto scores = scoreNotes(note_powers);

#ifdef DEBUG
   const auto elapsed = clock.getElapsedTime().asMicroseconds() - start;
   fmt::println("{}us", elapsed);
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

#ifdef DEBUG
   const bool note_is_checkable = best_power > MIN_NOTE_POWER and ratio > MIN_NOTE_RATIO;
   const fmt::color print_color = note_is_checkable ? fmt::color::green : fmt::color::red;
   fmt::print(
      fmt::fg(print_color),
      "Best note: {}{}, power: {}, ratio: {:.2f}\n",
      format_as(detected_note.note),
      detected_note.octave,
      best_power,
      ratio);
#endif

   if (best_power < MIN_NOTE_POWER or ratio < MIN_NOTE_RATIO)
   {
      return true;
   }

   m_on_note_guessed(detected_note);
   return true;
}
