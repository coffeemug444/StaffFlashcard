#pragma once

#include "clickable.hpp"

#include <string>

class ToggleButton : public Clickable
{
public:
   explicit ToggleButton(const std::string& text, sf::Vector2f size = {})
      : Clickable{text, size, true}
   {
   }
};
