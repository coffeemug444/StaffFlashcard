#include "game/settings.hpp"

#include <doctest/doctest.h>

#include <sstream>

TEST_CASE("settings survive a round trip")
{
   for (const ThemeName theme : {ThemeName::NIGHT, ThemeName::PAPER})
   {
      const Settings settings{
         .theme = theme, .practice = {.smart = theme == ThemeName::NIGHT, .sprint = theme == ThemeName::PAPER,
                      .fretboard_hint = false,
                      .read_ahead = theme == ThemeName::PAPER},
         .window = theme == ThemeName::PAPER
            ? std::optional{WindowPlacement{.x = -20, .y = 40, .width = 1280, .height = 800}}
            : std::nullopt,
         .fullscreen = theme == ThemeName::PAPER};
      std::stringstream file;
      writeSettings(file, settings);
      CHECK(readSettings(file) == settings);
   }
}

TEST_CASE("damaged settings fall back to defaults")
{
   std::istringstream file{
      "theme\nnonsense 4\n\ntheme sepia\nsmart_practice maybe\nwindow 1 2 3\n"
      "window 0 0 -5 600\nwindow a b c d\nwindow 0 0 99999999 600\nfullscreen yes\n"};
   CHECK(readSettings(file) == Settings{});
}
