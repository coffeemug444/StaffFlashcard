#pragma once

#include "audio/attackDetector.hpp"
#include "audio/noteDetector.hpp"
#include "audio/windowStream.hpp"
#include "game/practiceSession.hpp"

#include <cstdint>
#include <span>

// Lets a practice session hear: analyses the sound for what the session asks
// for at the moment, and tells the session what was heard. For sound that
// arrives on the thread that the session is used on; the desktop app, where it
// does not, passes it on through a DetectionChannel instead.
class SessionListener
{
public:
   // The session must outlive this.
   explicit SessionListener(PracticeSession& session);

   // Forgets what was heard. Call it when an exercise starts.
   void reset();

   // Takes the sound as it arrives, as mono samples at
   // NoteDetector::SAMPLE_RATE. Returns whether the session moved on to
   // another target.
   bool hear(std::span<const std::int16_t> samples, PracticeSession::TimePoint now);

private:
   bool analyse(WindowStream::Window window, PracticeSession::TimePoint now);

   PracticeSession& m_session;
   WindowStream m_stream;
   NoteDetector m_detector;
   AttackDetector m_attack_detector;
};
