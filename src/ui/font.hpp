#pragma once

#include "bs_assert.hpp"
#include "platform/appPaths.hpp"

#include <SFML/Graphics/Font.hpp>

namespace ui
{

inline const sf::Font& font()
{
   static const sf::Font font = [] {
      sf::Font loaded;
      bs_assert(loaded.openFromFile(appFile("font.ttf")), "Could not load font.ttf");
      return loaded;
   }();
   return font;
}

} // namespace ui
