#include "game/sessionListener.hpp"
#include "music/fretboard.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <span>
#include <vector>

namespace
{

constexpr std::size_t SAMPLE_RATE = NoteDetector::SAMPLE_RATE;
constexpr std::size_t BLOCK = 1024; // as the browser sends them

// Somebody who plays to a session, note after note.
class Player
{
public:
   explicit Player(PracticeSession& session)
      : m_listener{session}
   {
      m_listener.reset();
   }

   PracticeSession::TimePoint now() const
   {
      return PracticeSession::TimePoint{}
         + std::chrono::milliseconds{std::uint64_t{m_played} * 1000 / SAMPLE_RATE};
   }

   // Strikes a string, and lets it ring until the session moved on or the time
   // is up. Returns whether it moved on.
   bool play(NoteOctave note, double seconds)
   {
      constexpr double LOW_E = 82.4069;
      const double frequency = LOW_E * std::exp2(noteOctaveIndex(note) / 12.0);
      std::vector<std::int16_t> sound(static_cast<std::size_t>(seconds * SAMPLE_RATE));
      for (std::size_t i = 0; i < sound.size(); ++i)
      {
         const double time = static_cast<double>(i) / SAMPLE_RATE;
         double sample = 0.0;
         for (int harmonic = 1; harmonic <= 4; ++harmonic)
         {
            sample += std::sin(2.0 * std::numbers::pi * frequency * harmonic * time)
               / (harmonic * harmonic);
         }
         sound.at(i) = static_cast<std::int16_t>(6000.0 * std::exp(-time) * sample);
      }
      for (std::size_t begin = 0; begin < sound.size(); begin += BLOCK)
      {
         const std::span block =
            std::span{sound}.subspan(begin, std::min(BLOCK, sound.size() - begin));
         m_played += block.size();
         if (m_listener.hear(block, now()))
         {
            return true;
         }
      }
      return false;
   }

private:
   SessionListener m_listener;
   std::size_t m_played{0};
};

Exercise firstPosition()
{
   return NotePractice{{{
      .name = "I", .notes = noteOctavesForPosition(1), .position = 1}}};
}

} // namespace

TEST_CASE("a drill moves on when the note it shows is heard")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(firstPosition(), PracticeSession::TimePoint{});
   Player player{session};
   for (int answered = 1; answered <= 10; ++answered)
   {
      const NoteOctave note = session.target().front();
      CAPTURE(pitchName(note));
      CHECK(player.play(note, 1.5));
      CHECK(session.answerCount() == answered);
   }
   for (const auto& [item, times] : history.items())
   {
      CAPTURE(item);
      CHECK(times.mistake_rate == 0.f);
   }
}

TEST_CASE("a drill waits while another note is heard")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(firstPosition(), PracticeSession::TimePoint{});
   Player player{session};
   const NoteOctave note = session.target().front();
   // A tritone away, so that neither is a harmonic of the other.
   const int pitch = noteOctaveIndex(note);
   const int wrong = pitch >= 6 ? pitch - 6 : pitch + 6;
   const Note spelling = chromaticNote((toneIndex(note.note) + 6) % SEMITONES);
   CHECK_FALSE(player.play(noteAtIndex(wrong, spelling), 1.5));
   CHECK(session.answerCount() == 0);
   CHECK(session.feedback() == PracticeSession::Feedback::INCORRECT);
   CHECK(player.play(note, 1.5));
   REQUIRE(history.items().size() == 1);
   CHECK(history.items().begin()->second.mistake_rate == 1.f);
}
