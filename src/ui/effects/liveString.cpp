#include "liveString.hpp"

#include "ui/animation.hpp"
#include "ui/text.hpp"
#include "ui/theme.hpp"

#include <cmath>
#include <format>
#include <numbers>

namespace
{

constexpr float TURN = 2.f * std::numbers::pi_v<float>;
constexpr float VIBRATIONS_PER_SECOND = 5.f;
constexpr float LEVEL_SECONDS = 0.08f;
constexpr float CENTS_SECONDS = 0.12f;
constexpr float MAX_CENTS = 50.f;
constexpr float IN_TUNE_CENTS = 8.f;

constexpr float THICKNESS = 3.f;
constexpr int SEGMENTS = 48;
constexpr float STRING_PART = 0.55f; // of the height; the scale is below it

void fillRect(sf::RenderTarget& target, sf::Vector2f center, sf::Vector2f size, sf::Color color)
{
   sf::RectangleShape shape{size};
   shape.setOrigin(size / 2.f);
   shape.setPosition(center);
   shape.setFillColor(color);
   target.draw(shape);
}

} // namespace

void LiveString::update(const Detection& detection, float elapsed_seconds)
{
   m_level = ui::approach(m_level, detection.level, LEVEL_SECONDS, elapsed_seconds);
   m_phase = std::fmod(m_phase + (VIBRATIONS_PER_SECOND * elapsed_seconds), 1.f);
   const bool measured = detection.lone_note.has_value();
   if (measured)
   {
      m_cents = ui::approach(m_cents, detection.cents, CENTS_SECONDS, elapsed_seconds);
   }
   m_cents_opacity =
      ui::approach(m_cents_opacity, measured ? 1.f : 0.f, CENTS_SECONDS, elapsed_seconds);
}

void LiveString::draw(sf::RenderTarget& target, const sf::FloatRect& area) const
{
   const theme::Theme& theme = theme::current();

   // A standing wave between two fixed ends.
   const float string_height = area.size.y * STRING_PART;
   const float string_y = area.position.y + (string_height / 2.f);
   const float amplitude =
      ((string_height / 2.f) - THICKNESS) * m_level * std::cos(TURN * m_phase);
   const sf::Color color = ui::mixColors(theme.staff, theme.note, m_level);
   sf::VertexArray string{sf::PrimitiveType::TriangleStrip};
   for (int i = 0; i <= SEGMENTS; ++i)
   {
      const float part = static_cast<float>(i) / static_cast<float>(SEGMENTS);
      const float y =
         string_y + (amplitude * std::sin(part * std::numbers::pi_v<float>));
      const float x = area.position.x + (part * area.size.x);
      string.append({.position = {x, y - (THICKNESS / 2.f)}, .color = color});
      string.append({.position = {x, y + (THICKNESS / 2.f)}, .color = color});
   }
   target.draw(string);

   const float center_x = area.getCenter().x;
   const float scale_y = area.position.y + string_height + 14.f;
   fillRect(target, {center_x, scale_y}, {area.size.x, 2.f}, theme.panel_outline);
   fillRect(target, {center_x, scale_y}, {2.f, 14.f}, theme.text_muted);
   if (m_cents_opacity < 0.02f)
   {
      return;
   }

   const bool in_tune = std::abs(m_cents) <= IN_TUNE_CENTS;
   const float offset = std::clamp(m_cents / MAX_CENTS, -1.f, 1.f) * area.size.x / 2.f;
   constexpr float RADIUS = 6.f;
   sf::CircleShape dot{RADIUS};
   dot.setOrigin({RADIUS, RADIUS});
   dot.setPosition({center_x + offset, scale_y});
   dot.setFillColor(ui::faded(in_tune ? theme.glow : theme.text_error, m_cents_opacity));
   target.draw(dot);

   if (m_cents_opacity > 0.5f)
   {
      ui::Label label{
         in_tune ? "in tune"
                 : std::format(
                      "{:.0f} cents {}", std::abs(m_cents), m_cents > 0.f ? "sharp" : "flat"),
         13.f,
         &theme::Theme::text_muted};
      label.placeCentered(center_x, scale_y + 14.f);
      target.draw(label);
   }
}
