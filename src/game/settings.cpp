#include "settings.hpp"

#include <array>
#include <istream>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>

namespace
{

struct Flag
{
   std::string_view key;
   bool* value;
};

std::array<Flag, 6> flagsOf(Settings& settings)
{
   return {{
      {.key = "smart_practice", .value = &settings.practice.smart},
      {.key = "sprint", .value = &settings.practice.sprint},
      {.key = "reacting_notes", .value = &settings.effects.reacting_notes},
      {.key = "lock_on_ring", .value = &settings.effects.lock_on_ring},
      {.key = "streak_heat", .value = &settings.effects.streak_heat},
      {.key = "live_string", .value = &settings.effects.live_string},
   }};
}

} // namespace

Settings readSettings(std::istream& in)
{
   Settings settings;
   std::string text;
   while (std::getline(in, text))
   {
      std::istringstream line{text};
      std::string key;
      std::string value;
      line >> key >> value;
      if (key == "theme")
      {
         settings.theme = value == "paper" ? ThemeName::PAPER : ThemeName::NIGHT;
      }
      for (const Flag& flag : flagsOf(settings))
      {
         if (key == flag.key and (value == "0" or value == "1"))
         {
            *flag.value = value == "1";
         }
      }
   }
   return settings;
}

void writeSettings(std::ostream& out, const Settings& settings)
{
   out << "theme " << (settings.theme == ThemeName::PAPER ? "paper" : "night") << '\n';
   Settings copy = settings;
   for (const Flag& flag : flagsOf(copy))
   {
      out << flag.key << ' ' << (*flag.value ? 1 : 0) << '\n';
   }
}
