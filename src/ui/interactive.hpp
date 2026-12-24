#pragma once

#include <SFML/Graphics/Drawable.hpp>
#include <SFML/System/Vector2.hpp>

#include <functional>
#include <vector>

// Anything that is drawn and reacts to the mouse: widgets, groups of widgets,
// and whole screens. Positions are in view coordinates.
class Interactive : public sf::Drawable
{
public:
   using Action = std::function<void()>;

   virtual void mouseMoved(sf::Vector2f pos) = 0;
   virtual void mouseDown(sf::Vector2f pos) = 0;
   virtual void mouseUp(sf::Vector2f pos) = 0;

   // Adds what a click in the last mouseUp() is to do, if it was one and does
   // anything. Whoever sends the mouse events calls this, and does it once
   // every widget has seen the event: see Screen.
   virtual void takeClicks(std::vector<Action>& /*actions*/) {}
};
