#pragma once

#include "ui/interactive.hpp"
#include "ui/theme.hpp"

#include <SFML/Graphics.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace ui
{

inline constexpr float BUTTON_HEIGHT = 42.f;
inline constexpr float BUTTON_GAP = 8.f;

enum class ButtonStyle : std::uint8_t
{
   STANDARD,
   PRIMARY,
   DANGER // for what cannot be undone
};

} // namespace ui

// Shared implementation of the rectangular controls in widgets.hpp. A click is
// a press and release on the control; releasing elsewhere cancels it.
class Clickable : public Interactive
{
public:
   bool checked() const { return m_checked; }
   // The colour of its text as it looks now, for what is drawn over it.
   sf::Color textColor() const { return colors().text; }
   bool hovered() const { return m_hovered; }
   // The area that reacts to the mouse, including any text beside the control.
   sf::FloatRect bounds() const;

   void setPosition(sf::Vector2f pos);
   void setSize(sf::Vector2f size);
   sf::Vector2f getSize() const;

   void setChecked(bool checked);
   void setEnabled(bool enabled);

   void mouseMoved(sf::Vector2f pos) override;
   void mouseDown(sf::Vector2f pos) override;
   void mouseUp(sf::Vector2f pos) override;

   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

protected:
   enum class Behaviour : std::uint8_t
   {
      MOMENTARY, // never checked
      TOGGLE,    // a click flips the checked state
      RADIO      // a click checks; only the owner can uncheck
   };

   // size == {} derives the size from the text. Without text_left the text is
   // centered.
   Clickable(
      const std::string& text,
      sf::Vector2f size,
      Behaviour behaviour,
      std::optional<float> text_left = std::nullopt,
      ui::ButtonStyle style = ui::ButtonStyle::STANDARD);

   virtual void onClick() {}

private:
   const theme::ButtonColors& colors() const;
   void placeText();

   sf::Text m_text;
   sf::FloatRect m_rect;
   Behaviour m_behaviour;
   ui::ButtonStyle m_style;
   std::optional<float> m_text_left;
   bool m_pressing{false};
   bool m_checked{false};
   bool m_hovered{false};
   bool m_enabled{true};
};
