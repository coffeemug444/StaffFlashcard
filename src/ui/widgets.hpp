#pragma once

#include "ui/clickable.hpp"

#include <functional>
#include <string>
#include <utility>
#include <vector>

// What a click does is not done within mouseUp(), but handed out by
// takeClicks(): see Screen.
class Button : public Clickable
{
public:
   Button(
      const std::string& text,
      Action on_click,
      sf::Vector2f size = {},
      ui::ButtonStyle style = ui::ButtonStyle::STANDARD)
      : Clickable{text, size, Behaviour::MOMENTARY, std::nullopt, style}
      , m_on_click{std::move(on_click)}
   {
   }

   void takeClicks(std::vector<Action>& actions) override
   {
      if (std::exchange(m_clicked, false))
      {
         actions.push_back(m_on_click);
      }
   }

private:
   void onClick() override { m_clicked = true; }

   Action m_on_click;
   bool m_clicked{false};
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
