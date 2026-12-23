#include "settings.hpp"

#include <array>
#include <istream>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>

namespace
{

constexpr long long MAX_WINDOW_SIZE = 16384;

struct Flag
{
   std::string_view key;
   bool* value;
};

std::array<Flag, 5> flagsOf(Settings& settings)
{
   return {{
      {.key = "smart_practice", .value = &settings.practice.smart},
      {.key = "sprint", .value = &settings.practice.sprint},
      {.key = "fretboard_hint", .value = &settings.practice.fretboard_hint},
      {.key = "read_ahead", .value = &settings.practice.read_ahead},
      {.key = "fullscreen", .value = &settings.fullscreen},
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
      if (key == "window")
      {
         // The first number was read as the value.
         std::istringstream numbers{text.substr(text.find(key) + key.size())};
         WindowPlacement window;
         long long width = 0;
         long long height = 0;
         if (numbers >> window.x >> window.y >> width >> height and width > 0
             and height > 0 and width <= MAX_WINDOW_SIZE and height <= MAX_WINDOW_SIZE)
         {
            window.width = static_cast<unsigned>(width);
            window.height = static_cast<unsigned>(height);
            settings.window = window;
         }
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
   if (settings.window.has_value())
   {
      out << "window " << settings.window->x << ' ' << settings.window->y << ' '
          << settings.window->width << ' ' << settings.window->height << '\n';
   }
}
