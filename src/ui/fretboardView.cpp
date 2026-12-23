#include "fretboardView.hpp"

#include "ui/animation.hpp"
#include "ui/text.hpp"
#include "ui/theme.hpp"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <string>
#include <vector>

namespace ui
{

namespace
{

constexpr float OPEN_WIDTH = 44.f; // string names and open string markers
constexpr float NUMBERS_HEIGHT = 18.f;
constexpr float FRET_THICKNESS = 2.f;
constexpr float NUT_THICKNESS = 5.f;
constexpr float MAX_MARKER_RADIUS = 11.f;
constexpr std::array INLAY_FRETS = {3, 5, 7, 9};
constexpr int DOUBLE_INLAY_FRET = 12;

void fillRect(sf::RenderTarget& target, const sf::FloatRect& rect, sf::Color color)
{
   sf::RectangleShape shape{rect.size};
   shape.setPosition(rect.position);
   shape.setFillColor(color);
   target.draw(shape);
}

void fillCircle(sf::RenderTarget& target, sf::Vector2f center, float radius, sf::Color color)
{
   sf::CircleShape shape{radius};
   shape.setOrigin({radius, radius});
   shape.setPosition(center);
   shape.setFillColor(color);
   target.draw(shape);
}

void drawLabel(
   sf::RenderTarget& target,
   const std::string& text,
   sf::Vector2f center,
   sf::Color color)
{
   sf::Text label = makeText(text, 12.f);
   const sf::FloatRect bounds = label.getGlobalBounds();
   label.move(center - bounds.getCenter());
   label.setFillColor(color);
   target.draw(label);
}

} // namespace

void drawFretboard(
   sf::RenderTarget& target,
   const sf::FloatRect& area,
   std::span<const FretMarker> markers,
   float opacity)
{
   const theme::Theme& theme = theme::current();
   const sf::FloatRect board{
      {area.position.x + OPEN_WIDTH, area.position.y},
      {area.size.x - OPEN_WIDTH, area.size.y - NUMBERS_HEIGHT},
   };
   const float fret_width = board.size.x / HIGHEST_FRET;
   const float string_gap = board.size.y / STRING_COUNT;

   // The middle of the space where the string is pressed down.
   const auto place_center = [&](FretPlace place) {
      const float x = place.fret == 0
         ? board.position.x - (OPEN_WIDTH * 0.3f)
         : board.position.x + ((static_cast<float>(place.fret) - 0.5f) * fret_width);
      const auto row = static_cast<float>(STRING_COUNT - 1 - place.string);
      return sf::Vector2f{x, board.position.y + ((row + 0.5f) * string_gap)};
   };

   fillRect(target, board, faded(theme.board, opacity));

   const float middle = board.position.y + (board.size.y / 2.f);
   const float inlay_radius = string_gap * 0.3f;
   for (const int fret : INLAY_FRETS)
   {
      const float x = place_center({.string = 0, .fret = fret}).x;
      fillCircle(target, {x, middle}, inlay_radius, faded(theme.inlay, opacity));
   }
   for (const float offset : {-string_gap, string_gap})
   {
      const float x = place_center({.string = 0, .fret = DOUBLE_INLAY_FRET}).x;
      fillCircle(target, {x, middle + offset}, inlay_radius, faded(theme.inlay, opacity));
   }

   for (int fret = 0; fret <= HIGHEST_FRET; ++fret)
   {
      const float thickness = fret == 0 ? NUT_THICKNESS : FRET_THICKNESS;
      const float x = board.position.x + (static_cast<float>(fret) * fret_width);
      fillRect(
         target,
         {{x - (thickness / 2.f), board.position.y}, {thickness, board.size.y}},
         faded(theme.fret, opacity));
      if (fret > 0)
      {
         drawLabel(
            target,
            std::to_string(fret),
            {x - (fret_width / 2.f), area.position.y + area.size.y - (NUMBERS_HEIGHT / 2.f)},
            faded(theme.text_muted, opacity));
      }
   }

   for (int string = 0; string < STRING_COUNT; ++string)
   {
      const float y = place_center({.string = string, .fret = 0}).y;
      const float thickness = 2.5f - (0.3f * static_cast<float>(string));
      fillRect(
         target,
         {{board.position.x, y - (thickness / 2.f)}, {board.size.x, thickness}},
         faded(theme.string, opacity));
      drawLabel(
         target,
         std::string{STRING_NAMES.at(string)},
         {area.position.x + 8.f, y},
         faded(theme.text_muted, opacity));
   }

   const float marker_radius = std::min(string_gap * 0.46f, MAX_MARKER_RADIUS);
   for (const FretMarker& marker : markers)
   {
      fillCircle(
         target, place_center(marker.place), marker_radius, faded(marker.color, opacity));
   }
}

void drawHeatmap(
   sf::RenderTarget& target,
   const sf::FloatRect& area,
   std::span<const SessionSummary::Place> places)
{
   constexpr float FAST_SECONDS = 1.f;
   constexpr float SLOW_SECONDS = 5.f;
   const auto heat_color = [](float seconds) {
      const theme::Theme& theme = theme::current();
      const float heat =
         std::clamp((seconds - FAST_SECONDS) / (SLOW_SECONDS - FAST_SECONDS), 0.f, 1.f);
      return mixColors(theme.heat_fast, theme.heat_slow, heat);
   };

   std::vector<FretMarker> markers;
   for (const SessionSummary::Place& place : places)
   {
      markers.push_back({.place = place.place, .color = heat_color(place.seconds)});
   }
   drawFretboard(target, area, markers);

   constexpr int STEPS = 5;
   constexpr float RADIUS = 8.f;
   constexpr float STEP = 22.f;
   const float legend_y = area.position.y + area.size.y + 24.f;
   const float dots_left = area.position.x + area.size.x - 250.f;
   for (int i = 0; i < STEPS; ++i)
   {
      const float seconds = std::lerp(
         FAST_SECONDS, SLOW_SECONDS, static_cast<float>(i) / static_cast<float>(STEPS - 1));
      sf::CircleShape dot{RADIUS};
      dot.setOrigin({RADIUS, RADIUS});
      dot.setPosition({dots_left + (static_cast<float>(i) * STEP), legend_y});
      dot.setFillColor(heat_color(seconds));
      dot.setOutlineColor(theme::current().fret);
      dot.setOutlineThickness(1.f);
      target.draw(dot);
   }
   Label fast{
      std::format("Quick, {:.0f} s or less", FAST_SECONDS), 14.f, &theme::Theme::text_muted};
   fast.placeLeftMiddle(dots_left - 18.f - fast.width(), legend_y);
   target.draw(fast);
   Label slow{
      std::format("Slow, {:.0f} s or more", SLOW_SECONDS), 14.f, &theme::Theme::text_muted};
   slow.placeLeftMiddle(dots_left + (STEPS * STEP) - 4.f, legend_y);
   target.draw(slow);
}

} // namespace ui
