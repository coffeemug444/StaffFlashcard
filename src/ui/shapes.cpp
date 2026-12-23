#include "shapes.hpp"

#include <SFML/Graphics/ConvexShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <array>
#include <cstddef>
#include <numbers>

namespace ui
{

namespace
{

constexpr std::size_t POINTS_PER_CORNER = 8;
constexpr float OUTLINE_THICKNESS = 1.5f;

} // namespace

void drawRoundedRect(
   sf::RenderTarget& target,
   const sf::FloatRect& rect,
   sf::Color fill,
   sf::Color outline,
   float radius)
{
   sf::ConvexShape shape{4 * POINTS_PER_CORNER};
   for (std::size_t i = 0; i < shape.getPointCount(); ++i)
   {
      // Clockwise from the left end of the top left corner.
      const std::size_t corner = i / POINTS_PER_CORNER;
      const float progress = static_cast<float>(i % POINTS_PER_CORNER)
         / static_cast<float>(POINTS_PER_CORNER - 1);
      const float angle =
         (2.f + static_cast<float>(corner) + progress) * std::numbers::pi_v<float> / 2.f;
      const bool right = corner == 1 or corner == 2;
      const bool bottom = corner >= 2;
      const sf::Vector2f center{
         right ? rect.size.x - radius : radius,
         bottom ? rect.size.y - radius : radius,
      };
      shape.setPoint(i, center + sf::Vector2f{radius, sf::radians(angle)});
   }
   shape.setPosition(rect.position);
   shape.setFillColor(fill);
   shape.setOutlineColor(outline);
   shape.setOutlineThickness(-OUTLINE_THICKNESS);
   target.draw(shape);
}

void drawRing(
   sf::RenderTarget& target,
   sf::Vector2f center,
   float radius,
   float progress,
   sf::Color fill,
   sf::Color track)
{
   constexpr std::size_t SEGMENTS = 64;
   const float thickness = radius * 0.24f;
   const auto draw_arc = [&](float turns, sf::Color color) {
      sf::VertexArray strip{sf::PrimitiveType::TriangleStrip};
      for (std::size_t i = 0; i <= SEGMENTS; ++i)
      {
         const float turn = turns * static_cast<float>(i) / static_cast<float>(SEGMENTS);
         const sf::Angle angle = sf::degrees((360.f * turn) - 90.f);
         strip.append({.position = center + sf::Vector2f{radius, angle}, .color = color});
         strip.append(
            {.position = center + sf::Vector2f{radius - thickness, angle}, .color = color});
      }
      target.draw(strip);
   };
   draw_arc(1.f, track);
   if (progress > 0.f)
   {
      draw_arc(progress, fill);
   }
}

void drawTick(sf::RenderTarget& target, const sf::FloatRect& box, sf::Color color)
{
   constexpr std::array<sf::Vector2f, 3> CORNERS = {{{0.27f, 0.53f}, {0.43f, 0.69f}, {0.74f, 0.33f}}};
   constexpr float THICKNESS = 0.11f;
   for (std::size_t i = 0; i + 1 < CORNERS.size(); ++i)
   {
      const sf::Vector2f start = box.position + box.size.componentWiseMul(CORNERS.at(i));
      const sf::Vector2f stroke = box.size.componentWiseMul(CORNERS.at(i + 1) - CORNERS.at(i));
      const float thickness = THICKNESS * box.size.x;
      sf::RectangleShape line{{stroke.length() + thickness, thickness}};
      line.setOrigin({thickness / 2.f, thickness / 2.f});
      line.setPosition(start);
      line.setRotation(stroke.angle());
      line.setFillColor(color);
      target.draw(line);
   }
}

} // namespace ui
