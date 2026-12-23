#include "music/fingering.hpp"

#include <doctest/doctest.h>

#include <algorithm>

namespace
{

using Steps = std::vector<std::vector<NoteOctave>>;

int highestFret(const std::vector<std::vector<FretPlace>>& fingering)
{
   int highest = 0;
   for (const auto& places : fingering)
   {
      for (const FretPlace& place : places)
      {
         highest = std::max(highest, place.fret);
      }
   }
   return highest;
}

} // namespace

TEST_CASE("every note gets one place that plays its pitch")
{
   const Steps steps = {
      {{Note::E, 0}, {Note::E, 3}}, {{Note::Ds, 2}}, {{Note::C, 2}},
      {{Note::E, 2}, {Note::G, 2}}, {{Note::A, 0}, {Note::D, 2}}};
   const auto fingering = fingerSteps(steps);
   REQUIRE(fingering.size() == steps.size());
   for (std::size_t i = 0; i < steps.size(); ++i)
   {
      REQUIRE(fingering.at(i).size() == steps.at(i).size());
      for (std::size_t n = 0; n < steps.at(i).size(); ++n)
      {
         const FretPlace place = fingering.at(i).at(n);
         CHECK(pitchAtFret(place.string, place.fret) == noteOctaveIndex(steps.at(i).at(n)));
      }
   }
}

TEST_CASE("a low melody stays in first position")
{
   // C major from the A string up to the high e string.
   const Steps steps = {
      {{Note::C, 0}}, {{Note::D, 0}}, {{Note::E, 1}}, {{Note::F, 1}}, {{Note::G, 1}},
      {{Note::A, 1}}, {{Note::B, 1}}, {{Note::C, 1}}, {{Note::D, 1}}, {{Note::E, 2}},
      {{Note::F, 2}}, {{Note::G, 2}}};
   CHECK(highestFret(fingerSteps(steps)) <= 3);
}

TEST_CASE("a high passage is played in one position instead of jumping about")
{
   // Around the ninth fret: A4 B4 C#5 D5 E5 D5 C#5 B4.
   const Steps steps = {
      {{Note::A, 2}}, {{Note::B, 2}}, {{Note::Cs, 2}}, {{Note::D, 2}}, {{Note::E, 3}},
      {{Note::D, 2}}, {{Note::Cs, 2}}, {{Note::B, 2}}};
   const auto fingering = fingerSteps(steps);
   int lowest = HIGHEST_FRET;
   for (const auto& places : fingering)
   {
      REQUIRE(places.size() == 1);
      lowest = std::min(lowest, places.front().fret);
   }
   CHECK(highestFret(fingering) - lowest <= 4);
}

TEST_CASE("chords use one string per note within a hand's reach")
{
   // An open C major chord, then G major.
   const Steps steps = {
      {{Note::C, 0}, {Note::E, 1}, {Note::G, 1}, {Note::C, 1}, {Note::E, 2}},
      {{Note::G, 0}, {Note::B, 0}, {Note::D, 0}, {Note::G, 1}, {Note::B, 1}, {Note::G, 2}}};
   const auto fingering = fingerSteps(steps);
   for (const auto& places : fingering)
   {
      REQUIRE_FALSE(places.empty());
      std::vector<int> strings;
      std::ranges::transform(places, std::back_inserter(strings), &FretPlace::string);
      std::ranges::sort(strings);
      CHECK(std::ranges::adjacent_find(strings) == strings.end());
   }
   CHECK(highestFret(fingering) <= 3);
}

TEST_CASE("steps that cannot be played get no places")
{
   // Two notes that are only on the low E string.
   const Steps steps = {{{Note::E, 0}, {Note::F, 0}}, {{Note::A, 0}}};
   const auto fingering = fingerSteps(steps);
   CHECK(fingering.at(0).empty());
   CHECK(fingering.at(1) == std::vector<FretPlace>{{.string = 1, .fret = 0}});
   CHECK(fingerSteps({}).empty());
}
