#include "game/settings.hpp"

#include <doctest/doctest.h>

#include <sstream>

TEST_CASE("settings survive a round trip")
{
   for (const ThemeName theme : {ThemeName::NIGHT, ThemeName::PAPER})
   {
      const Settings settings{
         .theme = theme, .practice = {.smart = theme == ThemeName::NIGHT, .sprint = theme == ThemeName::PAPER},
         .effects = {.lock_on_ring = theme == ThemeName::NIGHT, .live_string = true}};
      std::stringstream file;
      writeSettings(file, settings);
      CHECK(readSettings(file) == settings);
   }
}

TEST_CASE("damaged settings fall back to defaults")
{
   std::istringstream file{"theme\nnonsense 4\n\ntheme sepia\nsmart_practice maybe\n"};
   CHECK(readSettings(file) == Settings{});
}
