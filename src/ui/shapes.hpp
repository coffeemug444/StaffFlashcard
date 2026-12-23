#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RenderTarget.hpp>

namespace ui
{

inline constexpr float CORNER_RADIUS = 8.f;

// The outline is drawn inside the rectangle.
void drawRoundedRect(
   sf::RenderTarget& target,
   const sf::FloatRect& rect,
   sf::Color fill,
   sf::Color outline,
   float radius = CORNER_RADIUS);

// A check mark that fits the box.
void drawTick(sf::RenderTarget& target, const sf::FloatRect& box, sf::Color color);

} // namespace ui
