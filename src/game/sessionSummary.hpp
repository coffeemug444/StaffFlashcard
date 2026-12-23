#pragma once

#include "music/fretboard.hpp"

#include <span>
#include <string>
#include <vector>

// One finished target.
struct Answer
{
   std::string item; // as in PracticeHistory
   float seconds;
   std::vector<FretPlace> places; // where it could be played
};

struct SessionSummary
{
   struct Item
   {
      std::string name;
      float seconds; // average
   };
   struct Place
   {
      FretPlace place;
      float seconds; // average of everything that could be played there
   };

   int answers{0};
   float average_seconds{0.f};
   std::vector<Item> items; // slowest first
   std::vector<Place> places;
};

SessionSummary summarise(std::span<const Answer> answers);
