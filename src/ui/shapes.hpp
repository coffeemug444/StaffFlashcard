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
// More icons that fit a box: a cross, a pencil for renaming, and a bin for
// deleting.
void drawCross(sf::RenderTarget& target, const sf::FloatRect& box, sf::Color color);
void drawPencil(sf::RenderTarget& target, const sf::FloatRect& box, sf::Color color);
void drawBin(sf::RenderTarget& target, const sf::FloatRect& box, sf::Color color);

} // namespace ui
