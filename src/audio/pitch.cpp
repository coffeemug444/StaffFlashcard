#include "pitch.hpp"

#include "audio/noteDetector.hpp"
#include "bs_assert.hpp"
#include "music/fretboard.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <vector>

namespace
{

constexpr auto SAMPLE_RATE_HZ = static_cast<float>(NoteDetector::SAMPLE_RATE);
constexpr float LOW_E_FREQUENCY = 82.4069f;

// Short enough to react quickly, with several periods of a low string.
constexpr std::size_t ANALYSED_SAMPLES = 6000;
constexpr int MIN_LAG = NoteDetector::SAMPLE_RATE / 700;
constexpr int MAX_LAG = NoteDetector::SAMPLE_RATE / 50;

constexpr double SILENCE_POWER = 1000.0;
constexpr float MIN_CLARITY = 0.85f;
// The first peak that is nearly as high as the best one is the period; later
// ones are its multiples.
constexpr float PERIOD_PEAK_RATIO = 0.85f;

// How similar the samples are to themselves after each lag, from -1 to 1.
std::vector<float> similarityByLag(std::span<const float> samples)
{
   std::vector<float> out(MAX_LAG + 2, 0.f);
   for (std::size_t lag = 0; lag < out.size(); ++lag)
   {
      float product = 0.f;
      float energy = 0.f;
      for (std::size_t i = 0; i + lag < samples.size(); ++i)
      {
         const float a = samples[i];
         const float b = samples[i + lag];
         product += a * b;
         energy += (a * a) + (b * b);
      }
      out.at(lag) = energy > 0.f ? 2.f * product / energy : 0.f;
   }
   return out;
}

bool isPeak(const std::vector<float>& values, int index)
{
   return values.at(index) > values.at(index - 1) and values.at(index) >= values.at(index + 1);
}

// Fits a parabola through a peak to find its position between samples.
float refinePeak(const std::vector<float>& values, int index)
{
   const float left = values.at(index - 1);
   const float middle = values.at(index);
   const float right = values.at(index + 1);
   const float curvature = left - (2.f * middle) + right;
   const float offset = curvature < 0.f ? 0.5f * (left - right) / curvature : 0.f;
   return static_cast<float>(index) + offset;
}

std::optional<float> findPeriod(const std::vector<float>& similarity)
{
   // Skip the peak at zero lag.
   int first = 1;
   while (first < MAX_LAG and similarity.at(first) > 0.f)
   {
      ++first;
   }
   first = std::max(first, MIN_LAG);

   float best = 0.f;
   for (int lag = first; lag <= MAX_LAG; ++lag)
   {
      best = std::max(best, isPeak(similarity, lag) ? similarity.at(lag) : 0.f);
   }
   if (best < MIN_CLARITY)
   {
      return std::nullopt;
   }

   int lag = first;
   while (not isPeak(similarity, lag) or similarity.at(lag) < best * PERIOD_PEAK_RATIO)
   {
      ++lag;
   }
   float period = refinePeak(similarity, lag);

   // Measuring across several periods divides the error.
   for (int count = 2; period * static_cast<float>(count) < MAX_LAG - 2; ++count)
   {
      const int expected = static_cast<int>(std::lround(period * static_cast<float>(count)));
      for (const int candidate : {expected - 1, expected, expected + 1})
      {
         if (isPeak(similarity, candidate))
         {
            period = refinePeak(similarity, candidate) / static_cast<float>(count);
            break;
         }
      }
   }
   return period;
}

float levelOf(double power)
{
   constexpr double QUIET_DECIBELS = -55.0;
   constexpr double LOUD_DECIBELS = -12.0;
   constexpr double FULL_SCALE = 32768.0;
   const double decibels = 10.0 * std::log10(power / (FULL_SCALE * FULL_SCALE));
   return static_cast<float>(std::clamp(
      (decibels - QUIET_DECIBELS) / (LOUD_DECIBELS - QUIET_DECIBELS), 0.0, 1.0));
}

} // namespace

PitchReading measurePitch(std::span<const std::int16_t> window)
{
   bs_assert(window.size() == NoteDetector::WINDOW_SAMPLES, "Unexpected window size");
   const auto recent = window.last(ANALYSED_SAMPLES);
   const std::vector<float> samples(recent.begin(), recent.end());

   double power = 0.0;
   for (const float sample : samples)
   {
      power += static_cast<double>(sample) * sample;
   }
   power /= static_cast<double>(samples.size());
   if (power < SILENCE_POWER)
   {
      return {};
   }

   PitchReading reading{.level = levelOf(power)};
   if (const std::optional<float> period = findPeriod(similarityByLag(samples)))
   {
      reading.frequency = SAMPLE_RATE_HZ / *period;
   }
   return reading;
}

StringTuning closestString(float frequency)
{
   bs_assert(frequency > 0.f, "Frequencies are positive");
   const float pitch = SEMITONES * std::log2(frequency / LOW_E_FREQUENCY);
   StringTuning closest{.string = 0, .cents = std::numeric_limits<float>::infinity()};
   for (int string = 0; string < STRING_COUNT; ++string)
   {
      const float cents = 100.f * (pitch - static_cast<float>(pitchAtFret(string, 0)));
      if (std::abs(cents) < std::abs(closest.cents))
      {
         closest = {.string = string, .cents = cents};
      }
   }
   return closest;
}
