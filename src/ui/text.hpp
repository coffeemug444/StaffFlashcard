#pragma once

#include "ui/font.hpp"
#include "ui/theme.hpp"

#include <SFML/Graphics.hpp>

#include <string>
#include <string_view>

namespace ui
{

// Glyphs are rasterised larger than they are shown, so that they stay sharp
// when the window is enlarged.
inline constexpr float TEXT_OVERSAMPLING = 2.f;

inline sf::Text makeText(const sf::String& text, float size, bool bold = false)
{
   sf::Text out{font(), text, static_cast<unsigned>(size * TEXT_OVERSAMPLING)};
   out.setScale({1.f / TEXT_OVERSAMPLING, 1.f / TEXT_OVERSAMPLING});
   if (bold)
   {
      out.setStyle(sf::Text::Bold);
   }
   return out;
}

// Text in one of the theme's colours, looked up when it is drawn.
class Label : public sf::Drawable
{
public:
   using ColorRole = sf::Color theme::Theme::*;

   Label(std::string_view text, float size, ColorRole color, bool bold = false)
      : m_text{makeText(std::string{text}, size, bold)}
      , m_color{color}
   {
   }

   void setString(std::string_view text) { m_text.setString(std::string{text}); }
   void setColor(ColorRole color) { m_color = color; }

   float width() const { return m_text.getGlobalBounds().size.x; }

   // These align the visible ink rather than the text origin. Call them again
   // after changing the string.
   void placeLeft(float x, float top) { place({x, top}, {0.f, 0.f}); }
   void placeLeftMiddle(float x, float center_y) { place({x, center_y}, {0.f, 0.5f}); }
   void placeCentered(float center_x, float top) { place({center_x, top}, {0.5f, 0.f}); }

   void draw(sf::RenderTarget& target, sf::RenderStates states) const override
   {
      drawIn(target, states, theme::current().*m_color);
   }

   // In a colour that is not one of the theme's own, such as a button's.
   void drawIn(sf::RenderTarget& target, sf::RenderStates states, sf::Color color) const
   {
      sf::Text text = m_text;
      text.setFillColor(color);
      target.draw(text, states);
   }

private:
   void place(sf::Vector2f point, sf::Vector2f anchor)
   {
      const sf::FloatRect bounds = m_text.getGlobalBounds();
      m_text.move(point - bounds.position - bounds.size.componentWiseMul(anchor));
   }

   sf::Text m_text;
   ColorRole m_color;
};

} // namespace ui
