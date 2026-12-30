#include "game/settings.hpp"

#include <doctest/doctest.h>

#include <sstream>

TEST_CASE("settings survive a round trip")
{
   for (const Settings& settings :
        {Settings{.theme = ThemeName::PAPER, .fretboard_hint = false, .advanced = true},
         Settings{.theme = ThemeName::NIGHT, .fretboard_hint = true, .advanced = false}})
   {
      std::stringstream file;
      writeSettings(file, settings);
      CHECK(readSettings(file) == settings);
   }
}

TEST_CASE("damaged and unknown settings fall back to defaults")
{
   // The last three were settings once, and may still be saved.
   std::istringstream file{
      "theme\nnonsense 4\n\ntheme sepia\nfretboard_hint maybe\nadvanced yes\n"
      "sprint 1\nfullscreen 1\nwindow 0 0 1280 800\n"};
   CHECK(readSettings(file) == Settings{});
}
