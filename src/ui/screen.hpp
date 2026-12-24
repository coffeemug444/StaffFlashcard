#pragma once

#include "ui/interactive.hpp"

#include <vector>

// A whole page of the app. It passes the mouse on to the widgets it shows, and
// only when all of them have seen a click does it do what the click asks for.
// So the callback of a button may replace the widgets of its screen, its own
// button included.
class Screen : public Interactive
{
public:
   void mouseMoved(sf::Vector2f pos) override;
   void mouseDown(sf::Vector2f pos) override;
   void mouseUp(sf::Vector2f pos) override;

protected:
   // The widgets that are shown now. Others do not react to the mouse.
   virtual std::vector<Interactive*> widgets() = 0;
};
