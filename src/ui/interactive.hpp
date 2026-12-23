#pragma once

#include <SFML/Graphics/Drawable.hpp>
#include <SFML/System/Vector2.hpp>

// Anything that is drawn and reacts to the mouse: widgets, groups of widgets,
// and whole screens. Positions are in view coordinates.
class Interactive : public sf::Drawable
{
public:
   virtual void mouseMoved(sf::Vector2f pos) = 0;
   virtual void mouseDown(sf::Vector2f pos) = 0;
   virtual void mouseUp(sf::Vector2f pos) = 0;
};
