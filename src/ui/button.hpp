#pragma once

#include "clickable.hpp"

#include <functional>
#include <string>
#include <utility>

class Button : public Clickable
{
public:
   Button(
      const std::string& text,
      std::function<void()> on_click,
      sf::Vector2f size = {},
      ui::ButtonStyle style = ui::ButtonStyle::STANDARD)
      : Clickable{text, size, false, std::nullopt, style}
      , m_on_click{std::move(on_click)}
   {
   }

private:
   void onActivate() override
   {
      if (m_on_click)
      {
         m_on_click();
      }
   }

   std::function<void()> m_on_click;
};
