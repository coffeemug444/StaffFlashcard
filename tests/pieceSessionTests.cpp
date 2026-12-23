#include "audio/detectionChannel.hpp"
#include "game/practiceSelection.hpp"
#include "game/practiceSession.hpp"
#include "music/musicXml.hpp"

#include <doctest/doctest.h>

#include <algorithm>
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
      .values = {},
      .bar_starts = {},
      .left_out = 0,
   };
}

// What the detector reports while a piece is followed: notes that were struck.
bool strike(
   PracticeSession& session,
   const std::vector<NoteOctave>& notes,
   PracticeSession::TimePoint& now,
   std::chrono::milliseconds later = 500ms)
{
   now += later;
   return session.handleDetection(notes, now);
}

int missed(const PracticeSession& session)
{
   return static_cast<int>(std::ranges::count(session.answers(), true, &Answer::mistake));
}

} // namespace

TEST_CASE("a piece is followed in order and then finishes")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(
      piece({{LOW_A}, {LOW_B, F_SHARP}, {F_SHARP}}),
      START,
      {.sprint = true});
   auto now = START;

   CHECK_FALSE(session.isSprint());
   CHECK(session.readsAhead());
   CHECK(session.follows());
   CHECK(session.title() == "Study");
   CHECK(session.detail() == "1 of 3");
   REQUIRE(session.queue().size() == 3);
   CHECK(session.target() == std::vector{LOW_A});
   // F# is in the key signature.
   CHECK_FALSE(session.queue().at(2).notes.front().accidental.has_value());
   // One place for every note: the open A string, then two strings.
   CHECK(session.places() == std::vector<FretPlace>{{.string = 1, .fret = 0}});

   CHECK(strike(session, {LOW_A}, now));
   CHECK(session.target() == std::vector{LOW_B, F_SHARP});
   CHECK(session.places().size() == 2);
   CHECK_FALSE(session.queueGrew());
   // One note of two is not the step.
   CHECK_FALSE(strike(session, {F_SHARP}, now));
   CHECK(strike(session, {LOW_B}, now, 100ms));

   CHECK(session.phase(now) == PracticeSession::Phase::PLAYING);
   CHECK_FALSE(strike(session, {F_SHARP}, now)); // the last one: nothing follows
   CHECK(session.phase(now) == PracticeSession::Phase::FINISHED);
   CHECK(session.answers().size() == 3);
   CHECK(missed(session) == 0);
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
      REQUIRE(session.cheat(now)); // moves on at once
      CHECK(session.queue().size() == 4);
      CHECK(session.queueGrew());
   }
   REQUIRE(session.cheat(now));
   CHECK(session.queue().size() == 3);
   CHECK_FALSE(session.queueGrew());
   CHECK(session.detail() == "8 of 10");
   CHECK(session.answers().empty()); // cheated
}

TEST_CASE("the other notes of a chord do not count for the step after it")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(piece({{LOW_A, LOW_B}, {LOW_B}, {F_SHARP}, {LOW_A}}), START);
   auto now = START;
   REQUIRE_FALSE(strike(session, {LOW_A}, now));
   // The B of the same stroke is found a moment later, and once more.
   CHECK(strike(session, {LOW_B}, now, 50ms));
   CHECK_FALSE(strike(session, {LOW_B}, now, 100ms));
   CHECK(session.target() == std::vector{LOW_B});
   CHECK(strike(session, {LOW_B}, now, 300ms));
   CHECK(session.target() == std::vector{F_SHARP});
   CHECK(missed(session) == 0);
}

TEST_CASE("the next step and the one after it move on without a step")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   const NoteOctave high_d{Note::D, 2};
   session.start(piece({{LOW_A}, {LOW_B}, {F_SHARP}, {high_d}, {LOW_A}}), START);
   auto now = START;
   // Neither a note that is further ahead nor one that is not in the piece.
   CHECK_FALSE(strike(session, {F_SHARP}, now));
   CHECK_FALSE(strike(session, {high_d}, now));
   CHECK_FALSE(strike(session, {{Note::C, 1}}, now));
   CHECK(session.target() == std::vector{LOW_A});
   CHECK(session.answers().empty());
   CHECK(session.ghostNotes().empty());
   CHECK(session.feedback() == PracticeSession::Feedback::NONE);

   // One note of the next step is not enough: it may be a wrong note.
   CHECK_FALSE(strike(session, {LOW_B}, now));
   CHECK_FALSE(strike(session, {LOW_B}, now));
   CHECK(session.target() == std::vector{LOW_A});
   CHECK(strike(session, {F_SHARP}, now));
   CHECK(session.target() == std::vector{high_d});
   // The step that was left out is the mistake.
   REQUIRE(session.answers().size() == 3);
   CHECK(session.answers().at(0).mistake);
   CHECK_FALSE(session.answers().at(1).mistake);
   CHECK_FALSE(session.answers().at(2).mistake);
}

TEST_CASE("three steps in a row further on find the place again")
{
   const NoteOctave high_d{Note::D, 2};
   const NoteOctave high_e{Note::E, 2};
   const NoteOctave high_g{Note::G, 2};
   const Piece study = piece({{LOW_A}, {LOW_B}, {F_SHARP}, {high_d}, {high_e}, {high_g}});

   SUBCASE("in order and soon after each other")
   {
      PracticeHistory history;
      PracticeSession session{1, history};
      session.start(study, START);
      auto now = START;
      CHECK_FALSE(strike(session, {F_SHARP}, now));
      CHECK_FALSE(strike(session, {high_d}, now));
      CHECK(strike(session, {high_e}, now));
      CHECK(session.target() == std::vector{high_g});
      // The two steps before them were not played.
      REQUIRE(session.answers().size() == 5);
      CHECK(missed(session) == 2);
      CHECK(session.answers().at(1).mistake);
      CHECK_FALSE(session.answers().at(2).mistake);
   }
   SUBCASE("not together, with a pause or out of order")
   {
      PracticeHistory history;
      PracticeSession session{1, history};
      session.start(study, START);
      auto now = START;
      CHECK_FALSE(strike(session, {F_SHARP, high_d, high_e}, now));
      CHECK_FALSE(strike(session, {F_SHARP}, now));
      CHECK_FALSE(strike(session, {high_d}, now));
      CHECK_FALSE(strike(session, {high_e}, now, 2000ms));
      CHECK_FALSE(strike(session, {high_d}, now));
      CHECK_FALSE(strike(session, {F_SHARP}, now));
      CHECK_FALSE(strike(session, {high_g}, now));
      CHECK(session.target() == std::vector{LOW_A});
   }
}

TEST_CASE("a note of the next step does not move on by itself")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   const std::vector<std::vector<NoteOctave>> steps = {
      {LOW_A}, {LOW_B}, {LOW_A}, {F_SHARP}, {LOW_B}, {LOW_A}};
   session.start(piece(steps), START);
   auto now = START;
   REQUIRE(strike(session, {LOW_A}, now));

   SUBCASE("however often it is heard")
   {
      CHECK_FALSE(strike(session, {LOW_A}, now));
      CHECK_FALSE(strike(session, {LOW_A}, now));
      CHECK(session.target() == std::vector{LOW_B});
      CHECK(strike(session, {LOW_B}, now));
      CHECK(missed(session) == 0);
   }
   SUBCASE("but with a note of the step after it")
   {
      CHECK_FALSE(strike(session, {LOW_A}, now));
      CHECK(strike(session, {F_SHARP}, now));
      CHECK(session.target() == std::vector{LOW_B});
      CHECK(session.detail() == "5 of 6");
      CHECK(missed(session) == 1);
   }
   SUBCASE("unless that is the other note of one stroke")
   {
      CHECK_FALSE(strike(session, {LOW_A}, now));
      CHECK_FALSE(strike(session, {F_SHARP}, now, 50ms));
      CHECK(session.target() == std::vector{LOW_B});
   }
   SUBCASE("or comes too long after it")
   {
      CHECK_FALSE(strike(session, {LOW_A}, now));
      CHECK_FALSE(strike(session, {F_SHARP}, now, 2s));
      CHECK(session.target() == std::vector{LOW_B});
   }
}

TEST_CASE("two notes are both needed, one of them struck")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(piece({{LOW_A, F_SHARP}, {LOW_B}}), START);
   auto now = START + 500ms;
   const std::vector<NoteOctave> nothing;
   const std::vector<NoteOctave> pair = {LOW_A, F_SHARP};

   SUBCASE("one alone is not the step, however often")
   {
      CHECK_FALSE(strike(session, {LOW_A}, now));
      CHECK_FALSE(strike(session, {LOW_A}, now));
      now += 500ms;
      CHECK_FALSE(session.handleDetection(std::vector{LOW_A}, now, std::vector{LOW_A}));
   }
   SUBCASE("the other one may only have got louder")
   {
      CHECK_FALSE(session.handleDetection(nothing, now, std::vector{F_SHARP}));
      CHECK(strike(session, {LOW_A}, now, 100ms));
      CHECK(session.target() == std::vector{LOW_B});
   }
   SUBCASE("before or after")
   {
      CHECK_FALSE(strike(session, {LOW_A}, now));
      CHECK(session.handleDetection(nothing, now + 100ms, std::vector{F_SHARP}));
   }
   SUBCASE("but at the same time")
   {
      CHECK_FALSE(strike(session, {LOW_A}, now));
      CHECK_FALSE(session.handleDetection(nothing, now + 600ms, std::vector{F_SHARP}));
   }
   SUBCASE("and getting louder is not being struck")
   {
      CHECK_FALSE(session.handleDetection(nothing, now, pair));
      CHECK(session.target() == pair);
   }
}

TEST_CASE("a note that is heard early does not carry a pair")
{
   // The low note of the step is found a moment after a note of the next.
   const NoteOctave high_d{Note::D, 2};
   PracticeHistory history;
   PracticeSession session{1, history};
   auto now = START;

   SUBCASE("it is the next step, if that is one note")
   {
      session.start(piece({{LOW_A}, {F_SHARP}, {LOW_B}}), START);
      CHECK_FALSE(strike(session, {F_SHARP}, now));
      CHECK(strike(session, {LOW_A}, now, 100ms));
      CHECK(session.target() == std::vector{LOW_B});
   }
   SUBCASE("but only one note of two")
   {
      session.start(piece({{LOW_A}, {F_SHARP, high_d}, {LOW_B}}), START);
      CHECK_FALSE(strike(session, {F_SHARP}, now));
      CHECK(strike(session, {LOW_A}, now, 100ms));
      CHECK(session.target() == std::vector{F_SHARP, high_d});
      CHECK(strike(session, {high_d}, now, 100ms));
      CHECK(session.target() == std::vector{LOW_B});
   }
}

TEST_CASE("an octave cannot be told from its lower note")
{
   const NoteOctave a{Note::A, 1};
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(piece({{LOW_A, a}, {LOW_B}, {a, F_SHARP}, {LOW_B}}), START);
   auto now = START;
   CHECK(strike(session, {LOW_A}, now));
   CHECK(strike(session, {LOW_B}, now));
   // The upper note alone is no more than any note of a pair.
   CHECK_FALSE(strike(session, {a}, now));
}

TEST_CASE("a chord needs half of its notes, struck together")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   session.start(piece({{LOW_A, LOW_B, F_SHARP}, {LOW_A}}), START);
   auto now = START;
   CHECK_FALSE(strike(session, {LOW_A}, now));
   CHECK_FALSE(strike(session, {LOW_A}, now, 100ms)); // the same one again
   CHECK_FALSE(strike(session, {LOW_B}, now)); // too long after
   CHECK(strike(session, {F_SHARP}, now, 100ms));
   CHECK(session.target() == std::vector{LOW_A});
   CHECK(missed(session) == 0);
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
   CHECK(offered == PRACTICE_MODE_COUNT - 1); // all but the old intervals mode
}
