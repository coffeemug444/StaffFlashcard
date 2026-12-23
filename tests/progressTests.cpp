#include "game/progress.hpp"

#include <doctest/doctest.h>

#include <algorithm>

namespace
{

float secondsAt(const Progress& progress, FretPlace place)
{
   const auto it =
      std::ranges::find(progress.places, place, &SessionSummary::Place::place);
   REQUIRE(it != progress.places.end());
   return it->seconds;
}

} // namespace

TEST_CASE("an empty history has no progress")
{
   const Progress progress = summariseProgress({});
   CHECK(progress.sessions == 0);
   CHECK(progress.places.empty());
   CHECK(progress.days.empty());
   CHECK(progress.slowest.empty());
}

TEST_CASE("places show their own time, or else that of their pitch")
{
   PracticeHistory history;
   history.recordAnswer("B3", 6.f);
   history.recordAnswer("B3 @G", 1.f);
   // Two spellings of one place, the second answered twice.
   history.recordAnswer("A#2 @E", 1.f);
   history.recordAnswer("Bb2 @E", 4.f);
   history.recordAnswer("Bb2 @E", 4.f);
   history.recordAnswer("G major", 9.f);

   const Progress progress = summariseProgress(history);
   CHECK(secondsAt(progress, {.string = 3, .fret = 4}) == doctest::Approx(1.0));
   CHECK(secondsAt(progress, {.string = 4, .fret = 0}) == doctest::Approx(6.0));
   CHECK(secondsAt(progress, {.string = 2, .fret = 9}) == doctest::Approx(6.0));
   CHECK(secondsAt(progress, {.string = 0, .fret = 6}) == doctest::Approx(3.0));
   CHECK(progress.places.size() == 4);

   REQUIRE(progress.slowest.size() == 5);
   CHECK(progress.slowest.front().name == "G major");
   CHECK(progress.slowest.at(1).name == "B3");
   CHECK(progress.slowest.back().seconds == doctest::Approx(1.0));
}

TEST_CASE("sessions are combined by day")
{
   PracticeHistory history;
   history.recordSession(
      {.date = "2026-12-24", .answers = 10, .average_seconds = 2.f, .mistakes = 1, .exercise = "a"});
   history.recordSession(
      {.date = "2026-12-23", .answers = 10, .average_seconds = 4.f, .mistakes = 0, .exercise = "a"});
   history.recordSession(
      {.date = "2026-12-24", .answers = 30, .average_seconds = 1.f, .mistakes = 3, .exercise = "b"});

   const Progress progress = summariseProgress(history);
   CHECK(progress.sessions == 3);
   CHECK(progress.answers == 50);
   REQUIRE(progress.days.size() == 2);
   CHECK(progress.days.front().date == "2026-12-23");
   CHECK(progress.days.back().answers == 40);
   CHECK(progress.days.back().average_seconds == doctest::Approx(1.25));
   CHECK(progress.days.back().mistake_rate == doctest::Approx(0.1));
}
