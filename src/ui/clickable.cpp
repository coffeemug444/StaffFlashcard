#include "clickable.hpp"

#include "font.hpp"
#include "theme.hpp"

namespace
{

constexpr unsigned TEXT_SIZE = 22;
constexpr float TEXT_PADDING_X = 12.f;

}

Clickable::Clickable(
   const std::string& text,
   sf::Vector2f size,
   bool toggles,
   std::optional<float> text_left)
   : m_text{ui::font(), text, TEXT_SIZE}
   , m_toggles{toggles}
{
   m_text.setStyle(sf::Text::Bold);

   const sf::Vector2f background_size =
      size != sf::Vector2f{}
         ? size
         : sf::Vector2f{m_text.getGlobalBounds().size.x + (2.f * TEXT_PADDING_X),
                        ui::BUTTON_HEIGHT};
   m_background.setSize(background_size);
   m_background.setOutlineThickness(2.f);
   applyStyle(theme::STANDARD_FILL, theme::STANDARD_OUTLINE);

   // Center the glyph bounds rather than the text origin.
   const sf::FloatRect text_bounds = m_text.getGlobalBounds();
   const float x = text_left.has_value()
                      ? *text_left
                      : (background_size.x - text_bounds.size.x) / 2.f;
   m_text.setPosition({
      x - text_bounds.position.x,
      ((background_size.y - text_bounds.size.y) / 2.f) - text_bounds.position.y,
   });
}

void Clickable::setPosition(const sf::Vector2f& pos)
{
   move(pos - m_background.getPosition());
}

void Clickable::move(const sf::Vector2f& diff)
{
   m_background.move(diff);
   m_text.move(diff);
}

sf::Vector2f Clickable::getSize() const
{
   return m_background.getSize();
}

void Clickable::mouseMoved(const sf::Vector2f& pos)
{
   if (m_pressing)
   {
      return;
   }

   if (m_toggles && m_checked)
   {
      if (hovering(pos))
      {
         applyStyle(theme::HOVER_PRESSED_FILL, theme::HOVER_PRESSED_OUTLINE);
      }
      else
      {
         applyStyle(theme::PRESSED_FILL, theme::PRESSED_OUTLINE);
      }
   }
   else if (hovering(pos))
   {
      applyStyle(theme::HOVER_FILL, theme::HOVER_OUTLINE);
   }
   else
   {
      applyStyle(theme::STANDARD_FILL, theme::STANDARD_OUTLINE);
   }
}

void Clickable::mouseDown(const sf::Vector2f& pos)
{
   m_pressing = hovering(pos);
   if (m_pressing)
   {
      applyStyle(theme::PRESSING_FILL, theme::PRESSING_OUTLINE);
   }
}

void Clickable::mouseUp(const sf::Vector2f& pos)
{
   if (m_toggles)
   {
      if (not m_pressing)
      {
         return;
      }

      // Releasing outside an active toggle cancels it, matching the original behaviour.
      m_checked = not m_checked and hovering(pos);
      m_pressing = false;
      if (m_checked)
      {
         applyStyle(theme::HOVER_PRESSED_FILL, theme::HOVER_PRESSED_OUTLINE);
      }
      else
      {
         applyStyle(theme::HOVER_FILL, theme::HOVER_OUTLINE);
      }
      return;
   }

   if (m_pressing and hovering(pos))
   {
      applyStyle(theme::HOVER_FILL, theme::HOVER_OUTLINE);
      onActivate();
   }
   else
   {
      applyStyle(theme::STANDARD_FILL, theme::STANDARD_OUTLINE);
   }
   m_pressing = false;
}

void Clickable::draw(sf::RenderTarget& target, sf::RenderStates /*states*/) const
{
   target.draw(m_background);
   target.draw(m_text);
}

bool Clickable::hovering(const sf::Vector2f& pos) const
{
   return m_background.getGlobalBounds().contains(pos);
}

void Clickable::applyStyle(const sf::Color& fill, const sf::Color& outline)
{
   m_background.setFillColor(fill);
   m_background.setOutlineColor(outline);
}
