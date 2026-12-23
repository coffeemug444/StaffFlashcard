#include "settings.hpp"

#include <istream>
#include <ostream>
#include <sstream>
#include <string>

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
   }
   return settings;
}

void writeSettings(std::ostream& out, const Settings& settings)
{
   out << "theme " << (settings.theme == ThemeName::PAPER ? "paper" : "night") << '\n';
}
