#include "audio/detectionChannel.hpp"
#include "game/practiceSession.hpp"
#include "game/sessionSummary.hpp"
#include "music/chords.hpp"
#include "music/fretboard.hpp"
#include "music/intervals.hpp"

#include <doctest/doctest.h>

#include <array>
#include <set>

using namespace std::chrono_literals;

namespace
{

constexpr PracticeSession::TimePoint START{};
constexpr auto AFTER_TIMEOUT = START + 500ms;

Exercise positionPractice(int position)
{
   return NotePractice{{{
      .name = "position",
      .notes = noteOctavesForPosition(position),
      .position = position,
   }}};
}

Exercise freeplay(Note root)
{
   return Freeplay{.name = "free", .key_signature = keySignatureForKey(root, Key::MAJOR)};
}

} // namespace

TEST_CASE("a new note needs three consecutive correct guesses after the timeout")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(positionPractice(1), START);
   const std::vector<NoteOctave> target = session.target();
   REQUIRE(target.size() == 1);

   for (int i = 0; i < 5; ++i)
   {
      CHECK_FALSE(session.handleDetection(target, START + 499ms));
   }
   CHECK(session.feedback() == PracticeSession::Feedback::CORRECT);

   const std::array wrong = {noteAtIndex(
      noteOctaveIndex(target.front()) + 12, target.front().note)};
   CHECK_FALSE(session.handleDetection(target, AFTER_TIMEOUT));
   CHECK_FALSE(session.handleDetection(target, AFTER_TIMEOUT));
   CHECK_FALSE(session.handleDetection(wrong, AFTER_TIMEOUT));
   CHECK(session.feedback() == PracticeSession::Feedback::INCORRECT);
   REQUIRE(session.ghostNotes().size() == 1);
   CHECK(session.ghostNotes().front().note == wrong.front());

   CHECK_FALSE(session.handleDetection(target, AFTER_TIMEOUT));
   CHECK_FALSE(session.cheat(AFTER_TIMEOUT));
   CHECK(session.handleDetection(target, AFTER_TIMEOUT));
   CHECK(session.target() != target);
   CHECK(session.feedback() == PracticeSession::Feedback::NONE);
}

TEST_CASE("a target says which part of the neck it was chosen from")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(positionPractice(3), START);
   CHECK(session.queue().front().position == 3);
   CHECK_FALSE(session.queue().front().string.has_value());

   constexpr std::array a_string = {1};
   session.start(
      ChordPractice{.sets = generateIntervalSets(Note::C, INTERVALS.at(3), a_string)}, START);
   CHECK(session.queue().front().string == 1);

   constexpr std::array positions = {5};
   constexpr std::array strings = {0, 1, 2, 3, 4, 5};
   session.start(
      ChordPractice{
         .sets = generateChordSets(Note::C, ChordQuality::MAJOR, positions, strings)},
      START);
   CHECK(session.queue().front().position == 5);
   CHECK_FALSE(session.queue().front().string.has_value());
}

TEST_CASE("an answer keeps the notes as they were shown")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(positionPractice(1), START);
   const std::vector<NoteOctave> target = session.target();
   while (not session.handleDetection(target, AFTER_TIMEOUT)) {}
   const SessionSummary summary = summarise(session.answers());
   REQUIRE(summary.items.size() == 1);
   REQUIRE(summary.items.front().notes.size() == 1);
   CHECK(summary.items.front().notes.front().note == target.front());
}

TEST_CASE("restarting forgets the previous streak")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(positionPractice(1), START);
   session.cheat(AFTER_TIMEOUT);
   session.cheat(AFTER_TIMEOUT);
   session.start(positionPractice(1), START);
   CHECK_FALSE(session.cheat(AFTER_TIMEOUT));
   CHECK_FALSE(session.cheat(AFTER_TIMEOUT));
   CHECK(session.cheat(AFTER_TIMEOUT));
}

TEST_CASE("consecutive notes differ in pitch class and fret")
{
   PracticeHistory history;
   PracticeSession session{7, history};
   session.start(positionPractice(3), START);
   auto now = START;
   std::vector<NoteOctave> asked = {session.target().front()};
   for (int i = 0; i < 500; ++i)
   {
      now += 500ms;
      session.cheat(now);
      session.cheat(now);
      REQUIRE(session.cheat(now));
      const NoteOctave note = session.target().front();
      REQUIRE(toneIndex(note.note) != toneIndex(asked.back().note));
      REQUIRE(fretOfNote(note, 3) != fretOfNote(asked.back(), 3));
      for (std::size_t back = 1; back <= 3 and back <= asked.size(); ++back)
      {
         REQUIRE(note != asked.at(asked.size() - back));
      }
      asked.push_back(note);
   }
}

TEST_CASE("the first note can be an A")
{
   std::set<Note> first_notes;
   for (unsigned seed = 0; seed < 300; ++seed)
   {
      PracticeHistory history;
      PracticeSession session{seed, history};
      session.start(positionPractice(1), START);
      first_notes.insert(session.target().front().note);
   }
   CHECK(first_notes.contains(Note::A));
}

TEST_CASE("a selection with a single target does not hang")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   const Chord chord = {{Note::C, 1}, {Note::E, 2}, {Note::G, 2}};
   for (const Exercise& exercise :
        {Exercise{NotePractice{{{.name = "", .notes = {{Note::A, 0}}, .position = 1}}}},
         Exercise{ChordPractice{{{.name = "", .detail = "", .strings = {3, 4, 5}, .chords = {chord}}}}}})
   {
      session.start(exercise, START);
      session.cheat(AFTER_TIMEOUT);
      session.cheat(AFTER_TIMEOUT);
      CHECK(session.cheat(AFTER_TIMEOUT));
   }
}

TEST_CASE("partly correct chords highlight the matching notes only")
{
   const Chord chord = {{Note::C, 1}, {Note::E, 2}, {Note::G, 2}};
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(ChordPractice{{{.name = "", .detail = "", .strings = {3, 4, 5}, .chords = {chord}}}}, START);
   const std::array<NoteOctave, 2> heard = {{{Note::E, 2}, {Note::Gs, 2}}};
   session.handleDetection(heard, AFTER_TIMEOUT);
   CHECK(session.matchedNotes() == std::vector<NoteOctave>{{Note::E, 2}});
   CHECK(session.ghostNotes().empty());
}

TEST_CASE("freeplay shows the spelled note and ignores notes off the staff")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(freeplay(Note::F), START);
   CHECK(session.target().empty());
   CHECK(session.notes().empty());

   const std::array<NoteOctave, 1> a_sharp = {{{Note::As, 1}}};
   CHECK_FALSE(session.handleDetection(a_sharp, START));
   REQUIRE(session.notes().size() == 1);
   CHECK(session.notes().front().note == NoteOctave{Note::Bb, 1});
   CHECK(session.target().empty());

   for (const NoteOctave off_staff : {NoteOctave{Note::D, -1}, NoteOctave{Note::G, 3}})
   {
      const std::array heard = {off_staff};
      session.handleDetection(heard, START);
      CHECK(session.notes().front().note == NoteOctave{Note::Bb, 1});
   }
   const std::array<NoteOctave, 1> highest = {{{Note::F, 3}}};
   session.handleDetection(highest, START);
   CHECK(session.notes().front().note == highest.front());

   session.start(freeplay(Note::C), START);
   CHECK(session.notes().empty());
}

TEST_CASE("feedback holds and then fades")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(positionPractice(1), START);
   CHECK(session.feedbackIntensity(START) == 0.f);
   session.cheat(START);
   CHECK(session.feedbackIntensity(START + 120ms) == 1.f);
   CHECK(session.feedbackIntensity(START + 230ms) == doctest::Approx(0.5));
   CHECK(session.feedbackIntensity(START + 400ms) == 0.f);
}

TEST_CASE("the detection channel drops detections for an old target")
{
   const std::vector<NoteOctave> note = {{Note::E, 0}};
   DetectionChannel channel;
   channel.setTarget(note);
   const DetectionChannel::Target old_target = channel.target();
   CHECK(old_target.notes == note);
   channel.addDetection(old_target.generation, note);
   CHECK(channel.takeDetections().size() == 1);
   CHECK(channel.takeDetections().empty());

   channel.addDetection(old_target.generation, note);
   channel.setTarget(note);
   channel.addDetection(old_target.generation, note);
   CHECK(channel.takeDetections().empty());
}

TEST_CASE("the places to play are revealed after five seconds")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(
      NotePractice{{{.name = "", .notes = {{Note::E, 2}}, .string = 4}}}, START);
   CHECK(session.places() == std::vector{FretPlace{.string = 4, .fret = 5}});
   CHECK_FALSE(session.isRevealed(START + 5s));
   CHECK(session.isRevealed(START + 5100ms));

   session.start(
      NotePractice{{{.name = "", .notes = {{Note::E, 2}}, .position = 1}}}, START + 10s);
   CHECK(session.places() == std::vector{FretPlace{.string = 5, .fret = 0}});
   CHECK_FALSE(session.isRevealed(START + 11s));

   session.start(Freeplay{}, START);
   CHECK_FALSE(session.isRevealed(START + 60s));
}

TEST_CASE("the reveal can be switched off")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(positionPractice(1), START, {.fretboard_hint = false});
   CHECK_FALSE(session.isRevealed(START + 60s));
}

TEST_CASE("targets are counted from the start of the session")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(positionPractice(1), START);
   CHECK(session.targetNumber() == 1);
   while (not session.handleDetection(session.target(), START + 1s)) {}
   CHECK(session.targetNumber() == 2);
   session.start(positionPractice(1), START);
   CHECK(session.targetNumber() == 1);
}

TEST_CASE("the detection channel clears the pitch when tuning starts or stops")
{
   DetectionChannel channel;
   CHECK_FALSE(channel.target().tuning);
   channel.setTuning(true);
   CHECK(channel.target().tuning);
   channel.setPitch({.frequency = 110.f, .level = 0.5f});
   CHECK(channel.pitch().frequency == 110.f);
   channel.setTuning(false);
   CHECK_FALSE(channel.pitch().frequency.has_value());
}

TEST_CASE("the previous note is not a mistake while it rings on")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(positionPractice(1), START);
   const std::vector<NoteOctave> previous = session.target();
   PracticeSession::TimePoint now = START + 1s;
   while (not session.handleDetection(previous, now)) {}
   const auto shows_ghost = [&](const std::vector<NoteOctave>& played) {
      session.handleDetection(played, now);
      return not session.ghostNotes().empty();
   };

   for (int i = 0; i < 40; ++i)
   {
      now += 50ms;
      CHECK_FALSE(shows_ghost(previous));
   }

   SUBCASE("playing it again after a pause is")
   {
      now += 600ms;
      CHECK(shows_ghost(previous));
   }
   SUBCASE("playing it again after another wrong note is")
   {
      // Above the first position, so it is never the next note.
      const std::vector<NoteOctave> other = {{Note::E, 3}};
      for (int i = 0; i < 3; ++i)
      {
         now += 50ms;
         CHECK(shows_ghost(other));
      }
      now += 50ms;
      session.handleDetection(previous, now);
      REQUIRE(session.ghostNotes().size() == 1);
      CHECK(session.ghostNotes().front().note == previous.front());
   }
}

TEST_CASE("reading ahead keeps the next three notes in view")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   PracticeSession::TimePoint now = START;
   session.start(positionPractice(1), now);
   REQUIRE(session.queue().size() == 4);

   for (int i = 0; i < 50; ++i)
   {
      const std::deque<PracticeSession::Target> before = session.queue();
      CHECK(session.notes().front().note == before.front().notes.front().note);
      CHECK(session.places() == before.front().places);
      // No pitch class comes twice in a row.
      for (std::size_t n = 1; n < before.size(); ++n)
      {
         CHECK(toneIndex(before[n].notes.front().note.note)
               != toneIndex(before[n - 1].notes.front().note.note));
      }

      now += 1s;
      while (not session.handleDetection(session.target(), now)) {}
      const std::deque<PracticeSession::Target>& after = session.queue();
      REQUIRE(after.size() == 4);
      for (std::size_t n = 0; n < 3; ++n)
      {
         CHECK(after[n].notes.front().note == before[n + 1].notes.front().note);
         CHECK(after[n].item == before[n + 1].item);
      }
   }
   // The answers are those of the note that was current.
   CHECK(session.answers().size() == 50);
}

TEST_CASE("only single notes are read ahead")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(freeplay(Note::C), START);
   CHECK(session.queue().size() == 1);
   const std::array<int, 6> strings = {0, 1, 2, 3, 4, 5};
   const std::array<int, 1> positions = {1};
   session.start(
      ChordPractice{generateChordSets(Note::C, ChordQuality::MAJOR, positions, strings)},
      START);
   CHECK(session.queue().size() == 1);
   CHECK(session.notes().size() == 3);
}
