#pragma once

#include "clickable.hpp"

#include <string>

class Checkbox : public Clickable
{
public:
   explicit Checkbox(const std::string& text)
      : Clickable{text, {26.f, 26.f}, true, 36.f}
   {
   }
};
