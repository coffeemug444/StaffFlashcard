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
   bool toggles,
   std::optional<float> text_left,
   ui::ButtonStyle style,
   bool radio)
   : m_text{ui::font(), text, TEXT_SIZE}
   , m_toggles{toggles}
   , m_radio{radio}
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
   m_background.setSize(background_size);
   m_background.setOutlineThickness(2.f);
   setSize(background_size);
   refreshStyle();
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

void Clickable::setSize(const sf::Vector2f& size)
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

void Clickable::setText(const std::string& text)
{
   m_text.setString(text);
   setSize(m_background.getSize());
}

void Clickable::setChecked(bool checked)
{
   if (not m_toggles)
   {
      return;
   }
   m_checked = checked;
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

void Clickable::mouseMoved(const sf::Vector2f& pos)
{
   m_hovered = hovering(pos);
   if (not m_pressing)
   {
      refreshStyle();
   }
}

void Clickable::mouseDown(const sf::Vector2f& pos)
{
   m_hovered = hovering(pos);
   m_pressing = m_enabled and m_hovered;
   refreshStyle();
}

void Clickable::mouseUp(const sf::Vector2f& pos)
{
   const bool was_pressing = m_pressing;
   m_pressing = false;
   m_hovered = hovering(pos);

   if (m_enabled and m_toggles)
   {
      if (was_pressing)
      {
         // Radio controls stay checked when clicked again; toggles uncheck.
         // Releasing outside cancels either kind.
         if (m_radio)
         {
            m_checked = m_hovered;
         }
         else
         {
            m_checked = not m_checked and m_hovered;
         }
         refreshStyle();
         onActivate();
      }
      else
      {
         refreshStyle();
      }
      return;
   }

   if (m_enabled and was_pressing and m_hovered)
   {
      onActivate();
   }
   refreshStyle();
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

   if (m_toggles and m_checked)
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
