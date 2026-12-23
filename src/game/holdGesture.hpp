#pragma once

#include <chrono>
#include <optional>

// Recognises a sound that is held for a while, tolerating short dropouts. The
// sound must stop before the gesture can be completed again.
class HoldGesture
{
public:
   using TimePoint = std::chrono::steady_clock::time_point;

   // Call this regularly. Returns true once when the hold is complete.
   bool update(bool sounding, TimePoint now);

   // Whether the sound of a completed gesture is still ringing.
   bool needsRelease() const { return m_needs_release; }
   // From 0 to 1.
   float progress() const { return m_progress; }

private:
   std::optional<TimePoint> m_start;
   TimePoint m_last_heard;
   bool m_needs_release{false};
   float m_progress{0.f};
};
