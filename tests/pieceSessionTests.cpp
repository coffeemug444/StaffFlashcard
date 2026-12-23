#include "audio/detectionChannel.hpp"
#include "game/practiceSelection.hpp"
#include "game/practiceSession.hpp"
#include "music/musicXml.hpp"

#include <doctest/doctest.h>

#include <sstream>

using namespace std::chrono_literals;

namespace
{

constexpr PracticeSession::TimePoint START{};

const NoteOctave LOW_A{Note::A, 0};
const NoteOctave LOW_B{Note::B, 0};
const NoteOctave F_SHARP{Note::Fs, 1};

Piece piece(std::vector<std::vector<NoteOctave>> steps)
{
   return {
      .title = "Study",
      .key_signature = keySignatureForFifths(1),
      .steps = std::move(steps),
   };
}

// Plays the notes until they are accepted or clearly are not.
bool play(
   PracticeSession& session,
   const std::vector<NoteOctave>& notes,
   PracticeSession::TimePoint& now)
{
   now += 500ms;
   for (int i = 0; i < 3; ++i)
   {
      now += 50ms;
      if (session.handleDetection(notes, now))
      {
         return true;
      }
   }
   return false;
}

} // namespace

TEST_CASE("a piece is played in order and then finishes")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(
      piece({{LOW_A}, {LOW_B, F_SHARP}, {F_SHARP}}),
      START,
      {.sprint = true, .read_ahead = false});
   auto now = START;

   CHECK_FALSE(session.isSprint());
   CHECK(session.readsAhead());
   CHECK(session.title() == "Study");
   CHECK(session.detail() == "1 of 3");
   REQUIRE(session.queue().size() == 3);
   CHECK(session.target() == std::vector{LOW_A});
   // F# is in the key signature.
   CHECK_FALSE(session.queue().at(2).notes.front().accidental.has_value());
   CHECK_FALSE(session.places().empty());

   CHECK(play(session, {LOW_A}, now));
   CHECK(session.target() == std::vector{LOW_B, F_SHARP});
   CHECK(session.places().empty());
   CHECK_FALSE(session.queueGrew());
   CHECK_FALSE(play(session, {F_SHARP}, now)); // only a part of it
   CHECK(session.ghostNotes().empty());
   CHECK(play(session, {LOW_B, F_SHARP}, now));

   CHECK(session.phase(now) == PracticeSession::Phase::PLAYING);
   CHECK_FALSE(play(session, {F_SHARP}, now)); // the last one: nothing follows
   CHECK(session.phase(now) == PracticeSession::Phase::FINISHED);
   CHECK(session.answers().size() == 3);
   CHECK(session.answers().at(1).item == "B2 + F#3");
   // The time a note of a piece takes is not what the history is about.
   CHECK(history.items().empty());

   // Playing it again starts from the top.
   session.start(session.exercise(), now);
   CHECK(session.phase(now) == PracticeSession::Phase::PLAYING);
   CHECK(session.target() == std::vector{LOW_A});
}

TEST_CASE("a long piece keeps the next three steps in view")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(piece(std::vector<std::vector<NoteOctave>>(10, {LOW_A})), START);
   CHECK(session.queue().size() == 4);
   auto now = START;
   for (int i = 0; i < 6; ++i)
   {
      session.cheat(now + 500ms);
      session.cheat(now + 500ms);
      REQUIRE(session.cheat(now + 500ms));
      now += 500ms;
      CHECK(session.queue().size() == 4);
      CHECK(session.queueGrew());
   }
   session.cheat(now + 500ms);
   session.cheat(now + 500ms);
   REQUIRE(session.cheat(now + 500ms));
   CHECK(session.queue().size() == 3);
   CHECK_FALSE(session.queueGrew());
   CHECK(session.detail() == "8 of 10");
   CHECK(session.answers().empty()); // cheated
}

TEST_CASE("a repeated note has to be struck again")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(piece({{LOW_A}, {LOW_A}, {LOW_A}, {LOW_B}}), START);
   auto now = START;
   REQUIRE(play(session, {LOW_A}, now));

   // It rings on: neither an answer nor a mistake.
   for (int i = 0; i < 40; ++i)
   {
      now += 50ms;
      REQUIRE_FALSE(session.handleDetection(std::vector{LOW_A}, now));
   }
   CHECK(session.feedback() == PracticeSession::Feedback::NONE);

   session.handleAttack();
   CHECK(play(session, {LOW_A}, now));

   // A pause does as well, if the attack was missed.
   now += 2s;
   CHECK(play(session, {LOW_A}, now));
   CHECK(session.target() == std::vector{LOW_B});
   CHECK_FALSE(session.answers().back().mistake);
}

TEST_CASE("a wrong note in a piece is shown and counted")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(piece({{LOW_A}, {LOW_B}}), START);
   auto now = START;
   CHECK_FALSE(play(session, {F_SHARP}, now));
   REQUIRE(session.ghostNotes().size() == 1);
   CHECK(session.ghostNotes().front().note == F_SHARP);
   CHECK(play(session, {LOW_A}, now));
   CHECK(session.answers().back().mistake);
}

TEST_CASE("the channel reports an attack once, and only for the current target")
{
   DetectionChannel channel;
   channel.setTarget({LOW_A});
   const auto old_generation = channel.target().generation;
   CHECK_FALSE(channel.takeAttack());
   channel.addAttack(old_generation);
   CHECK(channel.takeAttack());
   CHECK_FALSE(channel.takeAttack());

   channel.addAttack(old_generation);
   channel.setTarget({LOW_B});
   channel.addAttack(old_generation);
   CHECK_FALSE(channel.takeAttack());
}

TEST_CASE("the chosen piece is saved with the selection")
{
   PracticeSelection selection;
   setMode(selection, PracticeMode::PIECE);
   CHECK(selectionCount(selection) == 0);
   selection.piece = "Lagrima - Tarrega.musicxml";
   CHECK(selectionCount(selection) == 1);
   CHECK(describeExercise(selection) == "Piece Lagrima - Tarrega.musicxml");
   CHECK_FALSE(buildExercise(selection).has_value());

   std::stringstream file;
   writeSelection(file, selection);
   CHECK(readSelection(file) == selection);
}

TEST_CASE("each section remembers its last mode")
{
   PracticeSelection selection;
   CHECK(selection.last_modes == std::array{PracticeMode::SCALES, PracticeMode::PIECE});
   setMode(selection, PracticeMode::FREEPLAY);
   setMode(selection, PracticeMode::CHORDS);
   CHECK(selection.mode == PracticeMode::CHORDS);
   CHECK(selection.last_modes == std::array{PracticeMode::CHORDS, PracticeMode::FREEPLAY});

   std::stringstream file;
   writeSelection(file, selection);
   CHECK(readSelection(file) == selection);

   // Every mode is offered in exactly one section.
   std::size_t offered = 0;
   for (const PracticeSection section : {PracticeSection::DRILL, PracticeSection::PLAY})
   {
      for (const PracticeMode mode : modesIn(section))
      {
         CHECK(sectionOf(mode) == section);
         ++offered;
      }
   }
   CHECK(offered == PRACTICE_MODE_COUNT);
}
