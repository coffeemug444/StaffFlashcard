#pragma once

#include "pressable.hpp"

#include <SFML/Graphics.hpp>
#include <optional>
#include <string>

namespace ui
{

inline constexpr float BUTTON_HEIGHT = 38.f;
inline constexpr float BUTTON_GAP = 8.f;

enum class ButtonStyle
{
   STANDARD,
   PRIMARY
};

} // namespace ui

// Shared implementation for the rectangular clickable controls.
// Momentary buttons (Button) and sticky toggles (ToggleButton, Checkbox) only
// differ in whether activation toggles checked state and what happens on click.
class Clickable : public sf::Drawable, public Pressable
{
public:
   bool checked() const { return m_checked; }
   bool enabled() const { return m_enabled; }

   void setPosition(const sf::Vector2f& pos);
   void move(const sf::Vector2f& diff);
   void setSize(const sf::Vector2f& size);
   void setText(const std::string& text);
   sf::Vector2f getSize() const;

   void setChecked(bool checked);
   void setEnabled(bool enabled);

   void mouseMoved(const sf::Vector2f& pos) override;
   void mouseDown(const sf::Vector2f& pos) override;
   void mouseUp(const sf::Vector2f& pos) override;

   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

protected:
   // size == {} derives width from the text. Without text_left the text is centered.
   Clickable(
      const std::string& text,
      sf::Vector2f size,
      bool toggles,
      std::optional<float> text_left = std::nullopt,
      ui::ButtonStyle style = ui::ButtonStyle::STANDARD,
      bool radio = false);

   virtual void onActivate() {}

private:
   bool hovering(const sf::Vector2f& pos) const;
   void refreshStyle();
   void applyStyle(const sf::Color& fill, const sf::Color& outline);

   sf::Text m_text;
   sf::RectangleShape m_background;
   bool m_toggles;
   bool m_radio;
   bool m_pressing{false};
   bool m_checked{false};
   bool m_hovered{false};
   bool m_enabled{true};
   ui::ButtonStyle m_style;
   std::optional<float> m_text_left;
};
