#pragma once

#include "bs_assert.hpp"

#include <SFML/Graphics/Font.hpp>

namespace ui
{

// Loaded relative to the working directory; the binary is expected to run from build/bin.
inline const sf::Font& font()
{
   static const sf::Font font = [] {
      sf::Font loaded;
      bs_assert(loaded.openFromFile("font.ttf"));
      return loaded;
   }();
   return font;
}

} // namespace ui
