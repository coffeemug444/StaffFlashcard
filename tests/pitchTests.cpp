#include "audio/inputGain.hpp"
#include "audio/noteDetector.hpp"
#include "audio/pitch.hpp"
#include "music/fretboard.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <span>
#include <vector>

namespace
{

// A tone with a weak fundamental, as on low guitar strings.
std::vector<std::int16_t> synthesise(double frequency)
{
   constexpr std::array PARTIALS = {0.4, 1.0, 0.6, 0.3, 0.2};
   std::vector<std::int16_t> out;
   for (std::size_t i = 0; i < NoteDetector::WINDOW_SAMPLES; ++i)
   {
      double sample = 0.0;
      for (std::size_t partial = 0; partial < PARTIALS.size(); ++partial)
      {
         sample += PARTIALS.at(partial)
            * std::sin(2.0 * std::numbers::pi * frequency * static_cast<double>(partial + 1)
                       * static_cast<double>(i) / NoteDetector::SAMPLE_RATE);
      }
      out.push_back(static_cast<std::int16_t>(4000.0 * sample));
   }
   return out;
}

double openStringFrequency(int string, double cents)
{
   return 82.4069 * std::exp2((pitchAtFret(string, 0) + (cents / 100.0)) / 12.0);
}

} // namespace

TEST_CASE("the tuner measures strings that are far out of tune")
{
   for (int string = 0; string < STRING_COUNT; ++string)
   {
      for (const double cents : {-190.0, -100.0, -50.0, -3.0, 0.0, 30.0, 50.0, 190.0})
      {
         CAPTURE(string);
         CAPTURE(cents);
         const PitchReading reading =
            measurePitch(synthesise(openStringFrequency(string, cents)));
         REQUIRE(reading.frequency.has_value());
         const StringTuning tuning = closestString(*reading.frequency);
         CHECK(tuning.string == string);
         CHECK(std::abs(tuning.cents - cents) < 1.0);
      }
   }
}

TEST_CASE("a quiet microphone can tune, with the gain of the web app")
{
   constexpr std::size_t BLOCK_SAMPLES = 1024;
   constexpr double SHARE = 0.02; // of what an interface hears
   constexpr double NOISE = 0.0002;
   for (int string = 0; string < STRING_COUNT; ++string)
   {
      for (const double cents : {-60.0, -4.0, 25.0})
      {
         CAPTURE(string);
         CAPTURE(cents);
         // A second of noise, and then the string.
         const std::vector<std::int16_t> tone = synthesise(openStringFrequency(string, cents));
         std::vector<float> heard(NoteDetector::SAMPLE_RATE, 0.f);
         for (const std::int16_t sample : tone)
         {
            heard.push_back(static_cast<float>(SHARE * sample / 32768.0));
         }
         std::uint32_t random = 1;
         for (float& sample : heard)
         {
            random = (random * 1664525u) + 1013904223u;
            sample += static_cast<float>(
               SHARE * NOISE * ((static_cast<double>(random >> 8u) / 8388608.0) - 1.0));
         }
         InputGain gain;
         std::vector<std::int16_t> amplified;
         for (std::size_t start = 0; start < heard.size(); start += BLOCK_SAMPLES)
         {
            const std::size_t count = std::min(BLOCK_SAMPLES, heard.size() - start);
            const std::vector<std::int16_t> block =
               gain.amplify(std::span{heard}.subspan(start, count));
            amplified.insert(amplified.end(), block.begin(), block.end());
         }
         const std::span<const std::int16_t> all{amplified};
         // The noise before it is silence.
         CHECK_FALSE(
            measurePitch(all.first(NoteDetector::WINDOW_SAMPLES)).frequency.has_value());
         const PitchReading reading = measurePitch(all.last(NoteDetector::WINDOW_SAMPLES));
         REQUIRE(reading.frequency.has_value());
         const StringTuning tuning = closestString(*reading.frequency);
         CHECK(tuning.string == string);
         CHECK(std::abs(tuning.cents - cents) < 1.0);
      }
   }
}

TEST_CASE("silence and noise have no pitch")
{
   std::vector<std::int16_t> samples(NoteDetector::WINDOW_SAMPLES, 0);
   CHECK_FALSE(measurePitch(samples).frequency.has_value());
   CHECK(measurePitch(samples).level == 0.f);

   std::uint32_t state = 1;
   for (std::int16_t& sample : samples)
   {
      state = (state * 1664525u) + 1013904223u;
      sample = static_cast<std::int16_t>(static_cast<int>(state >> 19) - 4096);
   }
   CHECK_FALSE(measurePitch(samples).frequency.has_value());
   CHECK(measurePitch(samples).level > 0.f);
}
