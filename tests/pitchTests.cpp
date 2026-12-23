#include "audio/noteDetector.hpp"
#include "audio/pitch.hpp"
#include "music/fretboard.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <numbers>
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

} // namespace

TEST_CASE("the tuner measures strings that are far out of tune")
{
   for (int string = 0; string < STRING_COUNT; ++string)
   {
      for (const double cents : {-190.0, -100.0, -50.0, -3.0, 0.0, 30.0, 50.0, 190.0})
      {
         CAPTURE(string);
         CAPTURE(cents);
         const double frequency =
            82.4069 * std::exp2((pitchAtFret(string, 0) + (cents / 100.0)) / 12.0);
         const PitchReading reading = measurePitch(synthesise(frequency));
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
