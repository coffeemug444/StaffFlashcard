#include "audio/inputGain.hpp"
#include "audio/noteDetector.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <numbers>
#include <vector>

namespace
{

constexpr std::size_t BLOCK_SAMPLES = 1024;
constexpr double DETECTOR_SILENCE = 31.6; // the level it takes for silence

// Plays a tone for some time and returns what became of its last block.
std::vector<std::int16_t> play(InputGain& gain, double amplitude, double seconds)
{
   std::vector<std::int16_t> last;
   const auto blocks = static_cast<int>(
      seconds * static_cast<double>(NoteDetector::SAMPLE_RATE) / BLOCK_SAMPLES);
   for (int block = 0; block < std::max(blocks, 1); ++block)
   {
      std::vector<float> samples(BLOCK_SAMPLES);
      for (std::size_t i = 0; i < samples.size(); ++i)
      {
         // A whole number of periods in each block.
         const double phase = 2.0 * std::numbers::pi * 8.0 * static_cast<double>(i)
            / static_cast<double>(BLOCK_SAMPLES);
         samples.at(i) = static_cast<float>(amplitude * std::sin(phase));
      }
      last = gain.amplify(samples);
   }
   return last;
}

int peakOf(const std::vector<std::int16_t>& samples)
{
   int peak = 0;
   for (const int sample : samples)
   {
      peak = std::max(peak, std::abs(sample));
   }
   return peak;
}

double levelOf(const std::vector<std::int16_t>& samples)
{
   double sum = 0.0;
   for (const double sample : samples)
   {
      sum += sample * sample;
   }
   return std::sqrt(sum / static_cast<double>(samples.size()));
}

} // namespace

TEST_CASE("a loud input is not amplified")
{
   InputGain gain;
   play(gain, 0.001, 1.0);
   CHECK(peakOf(play(gain, 0.5, 0.1)) == doctest::Approx(0.5 * 32768).epsilon(0.01));
   CHECK(gain.gain() == 1.0);
}

TEST_CASE("a quiet input is amplified, but not until it clips")
{
   InputGain gain;
   play(gain, 0.00001, 1.0);
   // A phone, thirty times as quiet as an interface.
   const int peak = peakOf(play(gain, 0.01, 0.1));
   CHECK(peak > 6000);
   CHECK(peak < 12000);
}

TEST_CASE("background noise stays silence for the detector")
{
   for (const double noise : {0.00001, 0.0001, 0.0005})
   {
      InputGain gain;
      CHECK(levelOf(play(gain, noise, 60.0)) < DETECTOR_SILENCE);
      // After playing for a while without a pause, too.
      play(gain, 0.05, 30.0);
      CHECK(levelOf(play(gain, noise, 60.0)) < DETECTOR_SILENCE);
   }
}

TEST_CASE("an input that sends nothing before it starts is not taken for noiseless")
{
   InputGain gain;
   CHECK(peakOf(play(gain, 0.0, 1.0)) == 0);
   CHECK(levelOf(play(gain, 0.0004, 1.0)) < DETECTOR_SILENCE);
}

TEST_CASE("a note fades although the gain grows")
{
   InputGain gain;
   play(gain, 0.00001, 1.0);
   const double struck = levelOf(play(gain, 0.01, 0.1));
   // An octave of loudness in half a second.
   CHECK(levelOf(play(gain, 0.005, 0.5)) < 0.8 * struck);
}

TEST_CASE("a knock does not make the input quiet for long")
{
   InputGain gain;
   play(gain, 0.00001, 1.0);
   const double before = levelOf(play(gain, 0.02, 0.1));
   play(gain, 0.9, 0.0);
   CHECK(levelOf(play(gain, 0.02, 0.0)) < before / 5);
   CHECK(levelOf(play(gain, 0.02, 5.0)) > before / 2);
}

TEST_CASE("no samples are no problem")
{
   InputGain gain;
   CHECK(gain.amplify({}).empty());
   CHECK(gain.gain() == 1.0);
}
