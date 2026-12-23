#include "audio/attackDetector.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <numbers>
#include <vector>

namespace
{

constexpr int BLOCK_SAMPLES = 2205; // 50 ms

// A 220 Hz tone that fades from one level to another over the block.
std::vector<std::int16_t> block(double from, double to)
{
   std::vector<std::int16_t> out;
   for (int i = 0; i < BLOCK_SAMPLES; ++i)
   {
      const double position = static_cast<double>(i) / BLOCK_SAMPLES;
      const double level = from + ((to - from) * position);
      const double phase = 2.0 * std::numbers::pi * 220.0 * i / 44100.0;
      out.push_back(static_cast<std::int16_t>(32000.0 * level * std::sin(phase)));
   }
   return out;
}

} // namespace

TEST_CASE("a struck note is an attack, and its ringing is not")
{
   AttackDetector detector;
   CHECK_FALSE(detector.update(block(0.0, 0.0)));
   CHECK(detector.update(block(0.5, 0.5)));

   double level = 0.5;
   for (int i = 0; i < 20; ++i)
   {
      CHECK_FALSE(detector.update(block(level, level * 0.9)));
      level *= 0.9;
   }
   // Struck again while it still rings, with the rise spread over two blocks.
   const bool first = detector.update(block(level, 0.3));
   const bool second = detector.update(block(0.3, 0.5));
   CHECK((first or second));
   CHECK_FALSE(detector.update(block(0.5, 0.45)));
}

TEST_CASE("noise is no attack")
{
   AttackDetector detector;
   detector.update(block(0.0, 0.0));
   CHECK_FALSE(detector.update(block(0.004, 0.004)));
   CHECK_FALSE(detector.update(block(0.001, 0.001)));
   CHECK_FALSE(detector.update(block(0.008, 0.008)));
}

TEST_CASE("the first block after a reset is no attack")
{
   AttackDetector detector;
   detector.update(block(0.5, 0.5));
   detector.reset();
   CHECK_FALSE(detector.update(block(0.5, 0.5)));
}
