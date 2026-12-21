#pragma once

#include "ui/font.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Text.hpp>

#include <string>
#include <string_view>

namespace ui
{

inline sf::Text makeText(
   std::string_view text,
   unsigned character_size,
   sf::Color color,
   bool bold = false)
{
   sf::Text out{font(), std::string{text}, character_size};
   out.setFillColor(color);
   if (bold)
   {
      out.setStyle(sf::Text::Bold);
   }
   return out;
}

// The alignment helpers use the local glyph bounds, so the visible ink (rather
// than the text origin) is aligned to the requested point. They are safe to
// call repeatedly after the text moves or its string changes.
inline void placeLeft(sf::Text& text, float x, float top)
{
   const sf::FloatRect bounds = text.getLocalBounds();
   text.setPosition({x - bounds.position.x, top - bounds.position.y});
}

inline void placeLeftMiddle(sf::Text& text, float x, float center_y)
{
   const sf::FloatRect bounds = text.getLocalBounds();
   text.setPosition({
      x - bounds.position.x,
      center_y - (bounds.size.y / 2.f) - bounds.position.y,
   });
}

inline void placeCentered(sf::Text& text, float center_x, float top)
{
   const sf::FloatRect bounds = text.getLocalBounds();
   text.setPosition({
      center_x - (bounds.size.x / 2.f) - bounds.position.x,
      top - bounds.position.y,
   });
}

inline void placeRightMiddle(sf::Text& text, float right_x, float center_y)
{
   const sf::FloatRect bounds = text.getLocalBounds();
   text.setPosition({
      right_x - bounds.size.x - bounds.position.x,
      center_y - (bounds.size.y / 2.f) - bounds.position.y,
   });
}

} // namespace ui
