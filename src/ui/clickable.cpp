#include "clickable.hpp"

#include "font.hpp"
#include "theme.hpp"

namespace
{

constexpr unsigned TEXT_SIZE = 22;
constexpr float TEXT_PADDING_X = 12.f;

const theme::Palette& paletteFor(ui::ButtonStyle style)
{
   return style == ui::ButtonStyle::PRIMARY ? theme::PRIMARY_PALETTE
                                            : theme::STANDARD_PALETTE;
}

} // namespace

Clickable::Clickable(
   const std::string& text,
   sf::Vector2f size,
   Behaviour behaviour,
   std::optional<float> text_left,
   ui::ButtonStyle style)
   : m_text{ui::font(), text, TEXT_SIZE}
   , m_behaviour{behaviour}
   , m_style{style}
   , m_text_left{text_left}
{
   m_text.setStyle(sf::Text::Bold);

   sf::Vector2f background_size = size;
   if (background_size.x == 0.f and background_size.y == 0.f)
   {
      background_size = {
         m_text.getLocalBounds().size.x + (2.f * TEXT_PADDING_X),
         ui::BUTTON_HEIGHT,
      };
   }
   m_background.setOutlineThickness(2.f);
   setSize(background_size);
   refreshStyle();
}

void Clickable::setPosition(sf::Vector2f pos)
{
   const sf::Vector2f diff = pos - m_background.getPosition();
   m_background.move(diff);
   m_text.move(diff);
}

void Clickable::setSize(sf::Vector2f size)
{
   const sf::Vector2f origin = m_background.getPosition();
   m_background.setSize(size);

   // Center the glyph bounds rather than the text origin.
   const sf::FloatRect bounds = m_text.getLocalBounds();
   const float x = m_text_left.has_value()
                      ? *m_text_left
                      : (size.x - bounds.size.x) / 2.f;
   const float y = (size.y - bounds.size.y) / 2.f;
   m_text.setPosition({
      origin.x + x - bounds.position.x,
      origin.y + y - bounds.position.y,
   });
}

sf::Vector2f Clickable::getSize() const
{
   return m_background.getSize();
}

void Clickable::setChecked(bool checked)
{
   m_checked = checked and m_behaviour != Behaviour::MOMENTARY;
   refreshStyle();
}

void Clickable::setEnabled(bool enabled)
{
   m_enabled = enabled;
   if (not enabled)
   {
      m_pressing = false;
   }
   refreshStyle();
}

void Clickable::mouseMoved(sf::Vector2f pos)
{
   m_hovered = hovering(pos);
   if (not m_pressing)
   {
      refreshStyle();
   }
}

void Clickable::mouseDown(sf::Vector2f pos)
{
   m_hovered = hovering(pos);
   m_pressing = m_enabled and m_hovered;
   refreshStyle();
}

void Clickable::mouseUp(sf::Vector2f pos)
{
   m_hovered = hovering(pos);
   const bool clicked = m_pressing and m_hovered;
   m_pressing = false;
   if (clicked)
   {
      setChecked(m_behaviour == Behaviour::RADIO or not m_checked);
      onClick();
   }
   refreshStyle();
}

void Clickable::draw(sf::RenderTarget& target, sf::RenderStates /*states*/) const
{
   target.draw(m_background);
   target.draw(m_text);
}

bool Clickable::hovering(sf::Vector2f pos) const
{
   return m_background.getGlobalBounds().contains(pos);
}

void Clickable::refreshStyle()
{
   if (not m_enabled)
   {
      applyStyle(theme::DISABLED_FILL, theme::DISABLED_OUTLINE);
      m_text.setFillColor(theme::TEXT_DISABLED);
      return;
   }

   m_text.setFillColor(theme::TEXT_PRIMARY);
   const theme::Palette& palette = paletteFor(m_style);

   if (m_checked)
   {
      if (m_pressing)
      {
         applyStyle(palette.pressing_fill, palette.pressing_outline);
      }
      else if (m_hovered)
      {
         applyStyle(palette.hover_pressed_fill, palette.hover_pressed_outline);
      }
      else
      {
         applyStyle(palette.pressed_fill, palette.pressed_outline);
      }
      return;
   }

   if (m_pressing)
   {
      applyStyle(palette.pressing_fill, palette.pressing_outline);
   }
   else if (m_hovered)
   {
      applyStyle(palette.hover_fill, palette.hover_outline);
   }
   else
   {
      applyStyle(palette.fill, palette.outline);
   }
}

void Clickable::applyStyle(const sf::Color& fill, const sf::Color& outline)
{
   m_background.setFillColor(fill);
   m_background.setOutlineColor(outline);
}
