#pragma once

#include "music/fretboard.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RenderTarget.hpp>

#include <span>

namespace ui
{

struct FretMarker
{
   FretPlace place;
   sf::Color color;
};

// Draws the neck up to HIGHEST_FRET as in tablature, with the high e string on
// top. Open strings are marked to the left of the nut. The opacity is 0 to 1.
void drawFretboard(
   sf::RenderTarget& target,
   const sf::FloatRect& area,
   std::span<const FretMarker> markers,
   float opacity = 1.f);

} // namespace ui
