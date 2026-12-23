#include "clickable.hpp"

#include "ui/shapes.hpp"
#include "ui/text.hpp"

namespace
{

constexpr float TEXT_SIZE = 19.f;
constexpr float TEXT_PADDING_X = 16.f;

} // namespace

Clickable::Clickable(
   const std::string& text,
   sf::Vector2f size,
   Behaviour behaviour,
   std::optional<float> text_left,
   ui::ButtonStyle style)
   : m_text{ui::makeText(text, TEXT_SIZE, true)}
   , m_rect{{}, size}
   , m_behaviour{behaviour}
   , m_style{style}
   , m_text_left{text_left}
{
   if (size == sf::Vector2f{})
   {
      m_rect.size = {
         m_text.getGlobalBounds().size.x + (2.f * TEXT_PADDING_X),
         ui::BUTTON_HEIGHT,
      };
   }
   placeText();
}

void Clickable::setPosition(sf::Vector2f pos)
{
   m_rect.position = pos;
   placeText();
}

void Clickable::setSize(sf::Vector2f size)
{
   m_rect.size = size;
   placeText();
}

sf::Vector2f Clickable::getSize() const
{
   return m_rect.size;
}

void Clickable::placeText()
{
   // Center a capital letter vertically, so that labels with and without
   // descenders share a baseline.
   const sf::FloatRect capital = ui::makeText("H", TEXT_SIZE, true).getGlobalBounds();
   const float y = m_rect.position.y + ((m_rect.size.y - capital.size.y) / 2.f)
      - capital.position.y;

   m_text.setPosition({0.f, 0.f});
   const sf::FloatRect bounds = m_text.getGlobalBounds();
   const float left = m_text_left.value_or((m_rect.size.x - bounds.size.x) / 2.f);
   m_text.setPosition({m_rect.position.x + left - bounds.position.x, y});
}

void Clickable::setChecked(bool checked)
{
   m_checked = checked and m_behaviour != Behaviour::MOMENTARY;
}

void Clickable::setEnabled(bool enabled)
{
   m_enabled = enabled;
   m_pressing = m_pressing and enabled;
}

void Clickable::mouseMoved(sf::Vector2f pos)
{
   m_hovered = bounds().contains(pos);
}

void Clickable::mouseDown(sf::Vector2f pos)
{
   m_hovered = bounds().contains(pos);
   m_pressing = m_enabled and m_hovered;
}

void Clickable::mouseUp(sf::Vector2f pos)
{
   m_hovered = bounds().contains(pos);
   const bool clicked = m_pressing and m_hovered;
   m_pressing = false;
   if (clicked)
   {
      setChecked(m_behaviour == Behaviour::RADIO or not m_checked);
      onClick();
   }
}

void Clickable::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
   const theme::ButtonColors& style = colors();
   ui::drawRoundedRect(target, m_rect, style.fill, style.outline);

   sf::Text text = m_text;
   const bool text_is_beside = m_text_left.has_value(); // a checkbox
   if (text_is_beside and m_checked)
   {
      ui::drawTick(target, m_rect, style.text);
   }
   text.setFillColor(
      text_is_beside and m_enabled ? theme::current().text_primary : style.text);
   target.draw(text, states);
}

sf::FloatRect Clickable::bounds() const
{
   sf::FloatRect bounds = m_rect;
   if (m_text_left.has_value())
   {
      const sf::FloatRect text = m_text.getGlobalBounds();
      bounds.size.x = text.position.x + text.size.x - m_rect.position.x;
   }
   return bounds;
}

const theme::ButtonColors& Clickable::colors() const
{
   const theme::Theme& theme = theme::current();
   if (not m_enabled)
   {
      return theme.disabled;
   }
   const theme::ButtonPalette& palette = m_style == ui::ButtonStyle::PRIMARY ? theme.primary
      : m_style == ui::ButtonStyle::DANGER ? theme.danger
      : theme.standard;
   if (m_pressing)
   {
      return palette.pressing;
   }
   if (m_checked)
   {
      return m_hovered ? palette.checked_hovered : palette.checked;
   }
   return m_hovered ? palette.hovered : palette.normal;
}
