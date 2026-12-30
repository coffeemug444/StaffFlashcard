#pragma once

#include "audio/noteDetector.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <vector>

// Cuts sound into the windows that the detector analyses, as it arrives: one
// window for every 50 ms, however many samples arrive at once, because the
// detector counts windows.
class WindowStream
{
public:
   static constexpr std::size_t HOP_SAMPLES = NoteDetector::SAMPLE_RATE / 20; // 50 ms

   using Window = std::span<const std::int16_t>;

   // Calls `analyse` with every window of NoteDetector::WINDOW_SAMPLES samples
   // that these samples complete, oldest first.
   void add(std::span<const std::int16_t> samples, const std::function<void(Window)>& analyse);

   // Forgets the earlier samples.
   void reset();

private:
   std::vector<std::int16_t> m_buffer;
   std::size_t m_pending_samples{0}; // not yet at the end of a window
};
