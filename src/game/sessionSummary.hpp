#pragma once

#include "music/fretboard.hpp"
#include "music/scales.hpp"

#include <span>
#include <string>
#include <vector>

// One finished target.
struct Answer
{
   std::string item; // as in PracticeHistory
   float seconds;
   std::vector<FretPlace> places; // where it could be played
   bool mistake{false}; // a wrong note was played first
   std::vector<SpelledNote> notes{}; // as they were shown
};

struct SessionSummary
{
   struct Item
   {
      std::string name;
      float seconds; // average
      int mistakes{0};
      // Where it could be played when it took longest, and as what it was
      // shown then.
      std::vector<FretPlace> places{};
      std::vector<SpelledNote> notes{};
   };
   struct Place
   {
      FretPlace place;
      float seconds; // average of everything that could be played there
   };

   int answers{0};
   float average_seconds{0.f};
   int mistakes{0};
   std::vector<Item> items; // slowest first
   std::vector<Place> places;
};

SessionSummary summarise(std::span<const Answer> answers);
