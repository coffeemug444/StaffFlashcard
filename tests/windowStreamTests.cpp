#include "audio/windowStream.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstdint>
#include <numeric>
#include <span>
#include <vector>

namespace
{

constexpr std::size_t HOP = WindowStream::HOP_SAMPLES;
constexpr std::size_t WINDOW = NoteDetector::WINDOW_SAMPLES;

// The first sample of every window, when the sound arrives in chunks of a size.
std::vector<int> windowStarts(
   WindowStream& stream, std::span<const std::int16_t> sound, std::size_t chunk)
{
   std::vector<int> starts;
   for (std::size_t begin = 0; begin < sound.size(); begin += chunk)
   {
      stream.add(
         sound.subspan(begin, std::min(chunk, sound.size() - begin)),
         [&](WindowStream::Window window) {
            CHECK(window.size() == WINDOW);
            CHECK(window.back() - window.front() == static_cast<int>(WINDOW) - 1);
            starts.push_back(window.front());
         });
   }
   return starts;
}

} // namespace

TEST_CASE("sound is cut into the same windows however it arrives")
{
   // Every sample is its own position.
   std::vector<std::int16_t> sound(WINDOW + (4 * HOP) + 100);
   std::iota(sound.begin(), sound.end(), std::int16_t{0});
   const int hop = static_cast<int>(HOP);
   const std::vector<int> wanted{0, hop, 2 * hop, 3 * hop, 4 * hop};

   for (const std::size_t chunk : {std::size_t{128}, std::size_t{1000}, HOP, sound.size()})
   {
      CAPTURE(chunk);
      WindowStream stream;
      CHECK(windowStarts(stream, sound, chunk) == wanted);
      // What was heard before does not get into the windows after a reset.
      stream.reset();
      CHECK(windowStarts(stream, sound, chunk) == wanted);
   }
}
