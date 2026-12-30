#include "sessionListener.hpp"

#include <vector>

SessionListener::SessionListener(PracticeSession& session)
   : m_session{session}
{
}

void SessionListener::reset()
{
   m_stream.reset();
   m_detector.reset();
   m_attack_detector.reset();
}

bool SessionListener::hear(
   std::span<const std::int16_t> samples, PracticeSession::TimePoint now)
{
   bool moved_on = false;
   m_stream.add(samples, [&](WindowStream::Window window) {
      moved_on = analyse(window, now) or moved_on;
   });
   return moved_on;
}

bool SessionListener::analyse(WindowStream::Window window, PracticeSession::TimePoint now)
{
   if (m_attack_detector.update(window.last(WindowStream::HOP_SAMPLES)))
   {
      m_session.handleAttack();
   }
   const std::vector<NoteOctave> detected = m_detector.analyse(window, m_session.target());
   return not detected.empty() and m_session.handleDetection(detected, now);
}
