#include "windowStream.hpp"

#include <iterator>

void WindowStream::add(
   std::span<const std::int16_t> samples, const std::function<void(Window)>& analyse)
{
   constexpr std::size_t WINDOW_SAMPLES = NoteDetector::WINDOW_SAMPLES;

   m_buffer.insert(m_buffer.end(), samples.begin(), samples.end());
   m_pending_samples += samples.size();
   while (m_pending_samples >= HOP_SAMPLES)
   {
      m_pending_samples -= HOP_SAMPLES;
      const std::size_t end = m_buffer.size() - m_pending_samples;
      if (end >= WINDOW_SAMPLES)
      {
         analyse(Window{m_buffer}.subspan(end - WINDOW_SAMPLES, WINDOW_SAMPLES));
      }
   }

   const std::size_t kept = WINDOW_SAMPLES + m_pending_samples;
   if (m_buffer.size() > kept)
   {
      m_buffer.erase(
         m_buffer.begin(),
         std::next(m_buffer.begin(), static_cast<std::ptrdiff_t>(m_buffer.size() - kept)));
   }
}

void WindowStream::reset()
{
   m_buffer.clear();
   m_pending_samples = 0;
}
