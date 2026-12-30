#include "game/practiceHistory.hpp"
#include "game/practiceSession.hpp"

#include <doctest/doctest.h>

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
   CHECK(history.items().at("A2").average_seconds < 2.f);
}

TEST_CASE("the history survives a round trip and ignores damaged lines")
{
   PracticeHistory history;
   history.recordAnswer("G major", 2.5f);
   history.recordAnswer("B3 @G", 2.f, true);
   history.recordAnswer("B3 @G", 2.f, false);
   std::stringstream file;
   file << "item nan 2 0 A2\nitem -1 2 0 A2\nitem 3 0 0 A2\nitem 3 2 1.5 A2\nitem 3 2 0\n"
           "nonsense\n\n";
   history.write(file);

   PracticeHistory loaded;
   loaded.read(file);
   CHECK(loaded.items().size() == 2);
   CHECK(loaded.items().at("G major").average_seconds == 2.5f);
   CHECK(loaded.items().at("G major").mistake_rate == 0.f);
   CHECK(loaded.items().at("B3 @G").answers == 2);
   CHECK(loaded.items().at("B3 @G").mistake_rate == 0.5f);
}

TEST_CASE("a note is remembered for each place, starting from what is known of its pitch")
{
   const NoteOctave b3{Note::B, 1};
   const std::vector<FretPlace> everywhere = placesOfNote(b3);
   REQUIRE(everywhere.size() > 1);
   CHECK(noteItem(b3, everywhere) == "B3");
   CHECK(noteItem(b3, std::vector{FretPlace{.string = 3, .fret = 4}}) == "B3 @G");
   CHECK(noteItem({Note::E, 2}, std::vector{FretPlace{.string = 5, .fret = 0}}) == "E4 @e");

   PracticeHistory history;
   history.recordAnswer("E2", 2.f);
   history.recordAnswer("B3", 6.f);
   // Typical is the median, 6 seconds, until B3 is known on the G string.
   const std::vector<std::string> items = {"E2", "B3 @G", "B3 @B"};
   CHECK(history.weights(items) == std::vector{0.5, 1.0, 1.0});
   history.recordAnswer("B3 @G", 1.f);
   CHECK(history.weights(items) == std::vector{1.0, 0.5, 3.0});
}

TEST_CASE("items that are often missed get more weight")
{
   PracticeHistory history;
   const std::vector<std::string> items = {"clean", "other", "missed"};
   for (const std::string& item : items)
   {
      history.recordAnswer(item, 2.f, item == "missed");
   }
   CHECK(history.weights(items) == std::vector{1.0, 1.0, 2.0});
}

TEST_CASE("a wrong note that is clearly played counts as a mistake")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   PracticeSession::TimePoint now{};
   session.start(
      NotePractice{{{.name = "", .notes = {{Note::E, 0}, {Note::G, 0}}, .string = 0}}}, now);
   const std::vector<NoteOctave> wrong = {{Note::A, 0}};
   // Returns whether the answer counted as a mistake.
   const auto answer = [&] {
      const std::string item = session.queue().front().item;
      const auto rate = [&] {
         const auto times = history.items().find(item);
         return times != history.items().end() ? times->second.mistake_rate : 0.f;
      };
      const float before = rate();
      while (not session.handleDetection(session.target(), now)) {}
      return rate() > before;
   };

   // Too early to count, then too short, then interrupted.
   for (int i = 0; i < 5; ++i)
   {
      session.handleDetection(wrong, now + 100ms);
   }
   now += 1s;
   session.handleDetection(wrong, now);
   session.handleDetection(wrong, now);
   session.handleDetection(session.target(), now);
   session.handleDetection(wrong, now);
   session.handleDetection(wrong, now);
   const std::vector<NoteOctave> previous = session.target();
   CHECK_FALSE(answer());
   CHECK(session.answerCount() == 1);

   // The answered note rings on: no mistake either.
   for (int i = 0; i < 5; ++i)
   {
      now += 200ms;
      session.handleDetection(previous, now);
   }
   CHECK_FALSE(answer());

   now += 1s;
   for (int i = 0; i < 3; ++i)
   {
      session.handleDetection(wrong, now);
   }
   CHECK(answer());

   // The next target starts clean.
   now += 1s;
   CHECK_FALSE(answer());
}

TEST_CASE("practice asks for slow notes more often without repeating them")
{
   const std::vector<NoteOctave> notes = {
      {Note::E, 0}, {Note::F, 0}, {Note::G, 0}, {Note::A, 0},
      {Note::B, 0}, {Note::C, 0}, {Note::D, 0}, {Note::Fs, 0}};
   const auto count_a = [&](bool a_is_slow) {
      PracticeHistory history;
      for (const NoteOctave& note : notes)
      {
         history.recordAnswer(pitchName(note), a_is_slow and note.note == Note::A ? 10.f : 1.f);
      }
      PracticeSession session{1, history};
      PracticeSession::TimePoint now{};
      session.start(NotePractice{{{.name = "", .notes = notes}}}, now);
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
   const int random = count_a(false);
   CHECK(random > 25);
   CHECK(random < 75);
   // Not repeating recent notes limits this to about 1.5 times as often.
   CHECK(count_a(true) > random * 5 / 4);
}

TEST_CASE("answers are recorded unless they were cheated")
{
   PracticeHistory history;
   PracticeSession session{1, history};
   const PracticeSession::TimePoint start{};
   session.start(
      NotePractice{{{.name = "", .notes = {{Note::E, 0}}, .string = 0}}}, start);

   while (not session.cheat(start + 1s)) {}
   CHECK(session.answerCount() == 0);
   CHECK(history.items().empty());

   while (not session.handleDetection(session.target(), start + 4s)) {}
   CHECK(session.answerCount() == 1);
   // The exercise allows one place for the note, which is part of its name.
   REQUIRE(history.items().contains("E2 @E"));
   CHECK(history.items().at("E2 @E").average_seconds == doctest::Approx(3.0));
   CHECK(history.items().at("E2 @E").mistake_rate == 0.f);

   session.start(session.exercise(), start);
   CHECK(session.answerCount() == 0);
}
