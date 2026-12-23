#pragma once

#include "ui/clickable.hpp"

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
      : Clickable{text, size, Behaviour::MOMENTARY, std::nullopt, style}
      , m_on_click{std::move(on_click)}
   {
   }

private:
   void onClick() override { m_on_click(); }

   std::function<void()> m_on_click;
};

class ToggleButton : public Clickable
{
public:
   ToggleButton(const std::string& text, sf::Vector2f size, bool radio)
      : Clickable{text, size, radio ? Behaviour::RADIO : Behaviour::TOGGLE}
   {
   }
};

class Checkbox : public Clickable
{
public:
   explicit Checkbox(const std::string& text)
      : Clickable{text, {26.f, 26.f}, Behaviour::TOGGLE, 36.f}
   {
   }
};
