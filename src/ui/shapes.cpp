#include "shapes.hpp"

#include <SFML/Graphics/ConvexShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>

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

namespace
{

// A line between two points of the box, which are given as shares of its
// size, as is the thickness.
void drawStroke(
   sf::RenderTarget& target,
   const sf::FloatRect& box,
   sf::Vector2f from,
   sf::Vector2f to,
   float thickness,
   sf::Color color)
{
   const sf::Vector2f start = box.position + box.size.componentWiseMul(from);
   const sf::Vector2f stroke = box.size.componentWiseMul(to - from);
   const float width = thickness * box.size.x;
   sf::RectangleShape line{{stroke.length() + width, width}};
   line.setOrigin({width / 2.f, width / 2.f});
   line.setPosition(start);
   line.setRotation(stroke.angle());
   line.setFillColor(color);
   target.draw(line);
}

} // namespace

void drawTick(sf::RenderTarget& target, const sf::FloatRect& box, sf::Color color)
{
   constexpr float THICKNESS = 0.11f;
   drawStroke(target, box, {0.27f, 0.53f}, {0.43f, 0.69f}, THICKNESS, color);
   drawStroke(target, box, {0.43f, 0.69f}, {0.74f, 0.33f}, THICKNESS, color);
}

void drawCross(sf::RenderTarget& target, const sf::FloatRect& box, sf::Color color)
{
   constexpr float THICKNESS = 0.11f;
   drawStroke(target, box, {0.3f, 0.3f}, {0.7f, 0.7f}, THICKNESS, color);
   drawStroke(target, box, {0.7f, 0.3f}, {0.3f, 0.7f}, THICKNESS, color);
}

void drawPencil(sf::RenderTarget& target, const sf::FloatRect& box, sf::Color color)
{
   // The shaft, the end that is set off from it, and the point.
   drawStroke(target, box, {0.36f, 0.64f}, {0.62f, 0.38f}, 0.2f, color);
   drawStroke(target, box, {0.72f, 0.28f}, {0.74f, 0.26f}, 0.2f, color);
   sf::ConvexShape point{3};
   const std::array<sf::Vector2f, 3> corners = {{{0.17f, 0.83f}, {0.22f, 0.6f}, {0.4f, 0.78f}}};
   for (std::size_t i = 0; i < corners.size(); ++i)
   {
      point.setPoint(i, box.position + box.size.componentWiseMul(corners.at(i)));
   }
   point.setFillColor(color);
   target.draw(point);
}

void drawBin(sf::RenderTarget& target, const sf::FloatRect& box, sf::Color color)
{
   constexpr float THICKNESS = 0.08f;
   // The lid with its handle, the sides and the bottom, and two ribs.
   drawStroke(target, box, {0.2f, 0.3f}, {0.8f, 0.3f}, THICKNESS, color);
   drawStroke(target, box, {0.41f, 0.19f}, {0.59f, 0.19f}, THICKNESS, color);
   drawStroke(target, box, {0.28f, 0.3f}, {0.33f, 0.83f}, THICKNESS, color);
   drawStroke(target, box, {0.72f, 0.3f}, {0.67f, 0.83f}, THICKNESS, color);
   drawStroke(target, box, {0.33f, 0.83f}, {0.67f, 0.83f}, THICKNESS, color);
   drawStroke(target, box, {0.43f, 0.44f}, {0.44f, 0.7f}, THICKNESS, color);
   drawStroke(target, box, {0.57f, 0.44f}, {0.56f, 0.7f}, THICKNESS, color);
}

} // namespace ui
