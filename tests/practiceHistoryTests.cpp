#include "game/practiceHistory.hpp"
#include "game/practiceSession.hpp"
#include "game/sessionSummary.hpp"

#include <doctest/doctest.h>

#include <map>
#include <sstream>

using namespace std::chrono_literals;

TEST_CASE("slow items get more weight than quick ones")
{
   PracticeHistory history;
   const std::vector<std::string> items = {"quick", "typical", "slow", "missed", "unseen"};
   CHECK(history.weights(items) == std::vector<double>(5, 1.0));

   history.recordAnswer("quick", 0.1f);
   history.recordAnswer("typical", 2.f);
   history.recordAnswer("slow", 4.f);
   history.recordAnswer("missed", 100.f);
   const std::vector<double> weights = history.weights(items);
   CHECK(weights == std::vector{0.5, 0.5, 1.0, 3.0, 1.5});
}

TEST_CASE("recent answers count more")
{
   PracticeHistory history;
   for (int i = 0; i < 10; ++i)
   {
      history.recordAnswer("A2", 8.f);
   }
   for (int i = 0; i < 6; ++i)
   {
      history.recordAnswer("A2", 1.f);
   }
   CHECK(history.averageSeconds("A2").value() < 2.f);
}

TEST_CASE("the history survives a round trip and ignores damaged lines")
{
   PracticeHistory history;
   history.recordAnswer("G major", 2.5f);
   std::stringstream file;
   CHECK(history.recordScore("Strings E, A", 12));
   CHECK_FALSE(history.recordScore("Strings E, A", 12));
   CHECK_FALSE(history.recordScore("nothing", 0));
   file << "best x A\nbest -3 A\nbest 4\n";
   file << "time nan 2 A2\ntime -1 2 A2\ntime 3 0 A2\ntime 3 2\nnonsense\n\n";
   history.write(file);

   PracticeHistory loaded;
   loaded.read(file);
   CHECK(loaded.averageSeconds("G major") == 2.5f);
   CHECK_FALSE(loaded.averageSeconds("A2").has_value());
   CHECK(loaded.bestScore("Strings E, A") == 12);
   CHECK_FALSE(loaded.bestScore("A").has_value());
}

TEST_CASE("smart practice asks for slow notes more often without repeating them")
{
   const std::vector<NoteOctave> notes = {
      {Note::E, 0}, {Note::F, 0}, {Note::G, 0}, {Note::A, 0},
      {Note::B, 0}, {Note::C, 0}, {Note::D, 0}, {Note::Fs, 0}};
   const auto count_slow = [&](bool smart) {
      PracticeHistory history;
      for (const NoteOctave& note : notes)
      {
         history.recordAnswer(pitchName(note), note.note == Note::A ? 10.f : 1.f);
      }
      PracticeSession session{1, history};
      PracticeSession::TimePoint now{};
      session.start(NotePractice{{{.name = "", .notes = notes}}}, now, {.smart = smart});
      int slow = 0;
      for (int i = 0; i < 400; ++i)
      {
         const std::vector<NoteOctave> target = session.target();
         slow += target.front().note == Note::A ? 1 : 0;
         now += 600ms;
         while (not session.cheat(now)) {}
         CHECK(session.target() != target);
      }
      return slow;
   };
   const int random = count_slow(false);
   CHECK(random > 25);
   CHECK(random < 75);
   // Not repeating recent notes limits this to about 1.5 times as often.
   CHECK(count_slow(true) > random * 5 / 4);
}

TEST_CASE("answers are recorded unless they were cheated")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   const PracticeSession::TimePoint start{};
   session.start(
      NotePractice{{{.name = "", .notes = {{Note::E, 0}}, .string = 0}}}, start);

   while (not session.cheat(start + 1s)) {}
   CHECK(session.answers().empty());
   CHECK_FALSE(history.averageSeconds("E2").has_value());

   while (not session.handleDetection(session.target(), start + 4s)) {}
   REQUIRE(session.answers().size() == 1);
   CHECK(session.answers().front().seconds == doctest::Approx(3.0));
   CHECK(session.answers().front().places == std::vector{FretPlace{.string = 0, .fret = 0}});
   CHECK(history.averageSeconds("E2").value() == doctest::Approx(3.0));

   session.start(session.exercise(), start);
   CHECK(session.answers().empty());
}

TEST_CASE("the summary averages by item and by place")
{
   const FretPlace shared{.string = 0, .fret = 1};
   const std::vector<Answer> answers = {
      {.item = "F2", .seconds = 1.f, .places = {shared}},
      {.item = "F2", .seconds = 3.f, .places = {shared}},
      {.item = "E#2", .seconds = 5.f, .places = {shared}},
   };
   const SessionSummary summary = summarise(answers);
   CHECK(summary.answers == 3);
   CHECK(summary.average_seconds == doctest::Approx(3.0));
   REQUIRE(summary.items.size() == 2);
   CHECK(summary.items.front().name == "E#2");
   CHECK(summary.items.back().seconds == doctest::Approx(2.0));
   REQUIRE(summary.places.size() == 1);
   CHECK(summary.places.front().seconds == doctest::Approx(3.0));
   CHECK(summarise({}).answers == 0);
}

TEST_CASE("a sprint counts down, runs for a minute and never reveals")
{
   using Phase = PracticeSession::Phase;
   PracticeHistory history;
   PracticeSession session{1, history};
   const PracticeSession::TimePoint start{};
   const std::vector<NoteOctave> notes = {{Note::E, 0}, {Note::A, 0}};
   session.start(NotePractice{{{.name = "", .notes = notes}}}, start, {.sprint = true});

   CHECK(session.phase(start + 2900ms) == Phase::COUNTDOWN);
   CHECK(session.secondsUntilStart(start + 1500ms) == doctest::Approx(1.5));
   for (int i = 0; i < 5; ++i)
   {
      CHECK_FALSE(session.handleDetection(session.target(), start + 2900ms));
   }
   CHECK(session.feedbackIntensity(start + 2900ms) == 0.f);

   CHECK(session.phase(start + 3s) == Phase::PLAYING);
   CHECK(session.secondsLeft(start + 13s) == doctest::Approx(50.0));
   CHECK_FALSE(session.isRevealed(start + 30s));
   while (not session.handleDetection(session.target(), start + 5s)) {}
   CHECK(session.answers().front().seconds == doctest::Approx(2.0));

   CHECK(session.phase(start + 63s) == Phase::FINISHED);
   CHECK_FALSE(session.handleDetection(session.target(), start + 63s));

   session.start(session.exercise(), start);
   CHECK(session.phase(start + 1h) == Phase::PLAYING);
   session.start(Freeplay{}, start, {.sprint = true});
   CHECK(session.phase(start) == Phase::PLAYING);
}

TEST_CASE("skipping counts as a miss but not as an answer")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   const PracticeSession::TimePoint start{};
   const std::vector<NoteOctave> notes = {{Note::F, 0}, {Note::A, 0}};
   session.start(NotePractice{{{.name = "", .notes = notes}}}, start);
   const std::vector<NoteOctave> target = session.target();
   session.skip(start + 1s);
   CHECK(session.target() != target);
   CHECK(session.score() == 0);
   CHECK(history.averageSeconds(pitchName(target.front())) == PracticeHistory::MISS_SECONDS);

   const SessionSummary summary = summarise(session.answers());
   CHECK(summary.answers == 0);
   CHECK(summary.skipped == 1);
   CHECK(summary.average_seconds == 0.f);
   CHECK(summary.items.size() == 1);

   session.start(Freeplay{}, start);
   session.skip(start + 1s);
   CHECK(session.answers().empty());
}
