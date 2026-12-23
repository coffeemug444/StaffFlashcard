#include "holdGesture.hpp"

#include <algorithm>

namespace
{

using namespace std::chrono_literals;

constexpr std::chrono::duration<float> HOLD_TIME = 1s;
constexpr auto MAX_DROPOUT = 200ms;

} // namespace

bool HoldGesture::update(bool sounding, TimePoint now)
{
   if (sounding)
   {
      m_last_heard = now;
      m_start = m_start.value_or(now);
   }
   else if (not m_start.has_value() or now - m_last_heard > MAX_DROPOUT)
   {
      m_start.reset();
      m_needs_release = false;
   }

   if (not m_start.has_value() or m_needs_release)
   {
      m_progress = 0.f;
      return false;
   }
   m_progress = std::min((now - *m_start) / HOLD_TIME, 1.f);
   if (not sounding or m_progress < 1.f)
   {
      return false;
   }
   m_progress = 0.f;
   m_needs_release = true;
   return true;
}
