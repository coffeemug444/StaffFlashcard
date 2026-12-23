#pragma once

#include "game/practiceHistory.hpp"
#include "game/sessionSummary.hpp"

#include <string>
#include <vector>

// Everything the history knows, arranged for the progress screen.
struct Progress
{
   struct Day
   {
      std::string date; // YYYY-MM-DD
      int answers{0};
      float average_seconds{0.f};
      float mistake_rate{0.f}; // 0 to 1
   };
   struct Item
   {
      std::string name; // as in the history
      float seconds;
   };

   int sessions{0};
   int answers{0};
   // The answer time at each place on the fretboard. A place that was never
   // practised on its own shows what is known about its pitch.
   std::vector<SessionSummary::Place> places;
   std::vector<Day> days; // oldest first; only days with a session
   // The notes, chords and intervals that take longest, slowest first.
   std::vector<Item> slowest;
};

Progress summariseProgress(const PracticeHistory& history);
