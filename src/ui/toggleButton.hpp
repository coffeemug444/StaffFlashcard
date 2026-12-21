#pragma once

#include "clickable.hpp"

#include <functional>
#include <string>
#include <utility>

class ToggleButton : public Clickable
{
public:
   explicit ToggleButton(
      const std::string& text,
      sf::Vector2f size = {},
      std::function<void()> on_toggle = {},
      bool radio = false)
      : Clickable{text, size, true, std::nullopt, ui::ButtonStyle::STANDARD, radio}
      , m_on_toggle{std::move(on_toggle)}
   {
   }

protected:
   void onActivate() override
   {
      if (m_on_toggle)
      {
         m_on_toggle();
      }
   }

private:
   std::function<void()> m_on_toggle;
};
