#include "screen.hpp"

void Screen::mouseMoved(sf::Vector2f pos)
{
   for (Interactive* widget : widgets())
   {
      widget->mouseMoved(pos);
   }
}

void Screen::mouseDown(sf::Vector2f pos)
{
   for (Interactive* widget : widgets())
   {
      widget->mouseDown(pos);
   }
}

void Screen::mouseUp(sf::Vector2f pos)
{
   const std::vector<Interactive*> shown = widgets();
   std::vector<Action> actions;
   for (Interactive* widget : shown)
   {
      widget->mouseUp(pos);
   }
   for (Interactive* widget : shown)
   {
      widget->takeClicks(actions);
   }
   // The widgets may be gone after any of these.
   for (const Action& action : actions)
   {
      action();
   }
}
