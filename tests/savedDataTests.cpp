#include "game/savedData.hpp"

#include <doctest/doctest.h>

#include <sstream>

TEST_CASE("saved sections survive a round trip")
{
   SavedData data;
   data.set(saved::SETTINGS, "theme paper\nsprint 0\n");
   data.set("other", "name [Line] in");
   data.set(saved::SELECTION, "");
   data.set(saved::HISTORY, "item 1.5 3 0 A2 @E\n\nsession 2026-12-24 10 2 1 a\n\n\n");
   CHECK(data.section("other") == "name [Line] in\n");
   CHECK(data.section(saved::SELECTION).empty());
   CHECK(data.section(saved::HISTORY) == "item 1.5 3 0 A2 @E\n\nsession 2026-12-24 10 2 1 a\n");
   CHECK(data.section("unknown").empty());

   std::stringstream file;
   data.write(file);
   const SavedData read = SavedData::read(file);
   CHECK(read == data);

   // Writing it again changes nothing: the file does not grow.
   std::stringstream again;
   read.write(again);
   CHECK(again.str() == file.str());
}

TEST_CASE("setting a section replaces it and keeps the others")
{
   std::istringstream file{"stray line\n[settings]\ntheme paper\n\n[future_thing]\nx 1\n"};
   SavedData data = SavedData::read(file);
   data.set(saved::SETTINGS, "theme night\n");
   CHECK(data.section(saved::SETTINGS) == "theme night\n");
   CHECK(data.section("future_thing") == "x 1\n");
}
