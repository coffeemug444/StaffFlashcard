#include "progressScreen.hpp"

#include "ui/canvas.hpp"
#include "ui/fretboardView.hpp"
#include "ui/theme.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace
{

constexpr float LEFT = ui::CANVAS_MARGIN;
constexpr float WIDTH = ui::CANVAS_SIZE.x - (2.f * LEFT);
constexpr float TITLE_TOP = 32.f;
constexpr float SUBTITLE_TOP = 74.f;
constexpr float HEATMAP_TITLE_TOP = 116.f;
constexpr sf::FloatRect HEATMAP_AREA{{LEFT, 148.f}, {WIDTH, 162.f}};
constexpr float HEATMAP_NOTE_Y = HEATMAP_AREA.position.y + HEATMAP_AREA.size.y + 24.f;
constexpr float SECTION_TOP = 372.f;
constexpr float FOOTER_TOP = 564.f;
constexpr sf::Vector2f BACK_BUTTON_SIZE{120.f, ui::BUTTON_HEIGHT};

constexpr float SLOWEST_TOP = 406.f;
constexpr float SLOWEST_ROW_HEIGHT = 29.f;
constexpr float SLOWEST_TIME_LEFT = LEFT + 250.f;
constexpr std::size_t MAX_SLOWEST = 5;

// The trend is on the right. This is the plot itself; its labels are outside.
constexpr float TREND_LEFT = 400.f;
constexpr sf::FloatRect PLOT{{TREND_LEFT + 44.f, 430.f}, {420.f, 92.f}};
constexpr std::size_t MAX_DAYS = 30;
constexpr float LINE_THICKNESS = 2.f;
constexpr float POINT_RADIUS = 4.f;
constexpr float POINT_RING = 2.f;

void drawSegment(sf::RenderTarget& target, sf::Vector2f from, sf::Vector2f to, sf::Color color)
{
   const sf::Vector2f delta = to - from;
   sf::RectangleShape line{{delta.length(), LINE_THICKNESS}};
   line.setOrigin({0.f, LINE_THICKNESS / 2.f});
   line.setPosition(from);
   line.setRotation(delta.angle());
   line.setFillColor(color);
   target.draw(line);
}

void drawMessage(sf::RenderTarget& target, std::string_view text, float x, float top)
{
   ui::Label label{text, 15.f, &theme::Theme::text_muted};
   label.placeLeft(x, top);
   target.draw(label);
}

// "2026-12-23" as "23 Dec".
std::string shortDate(const std::string& date)
{
   constexpr std::array<std::string_view, 12> MONTHS = {
      "Jan", "Feb", "Mar", "Apr", "May", "Jun",
      "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
   const int month = std::atoi(date.substr(5, 2).c_str());
   const int day = std::atoi(date.substr(8, 2).c_str());
   if (month < 1 or month > 12)
   {
      return date;
   }
   return std::format("{} {}", day, MONTHS.at(static_cast<std::size_t>(month - 1)));
}

} // namespace

ProgressScreen::ProgressScreen(std::function<void()> back)
   : m_title{"Progress", 30.f, &theme::Theme::text_primary, true}
   , m_subtitle{"", 16.f, &theme::Theme::text_secondary}
   , m_heatmap_title{
        "How quickly you find each note", 16.f, &theme::Theme::text_secondary, true}
   , m_heatmap_note{
        "Each coloured dot is a note you have practised, shown where you play it.",
        14.f,
        &theme::Theme::text_muted}
   , m_slowest_title{"Slowest so far", 16.f, &theme::Theme::text_secondary, true}
   , m_trend_title{"Are you getting quicker?", 16.f, &theme::Theme::text_secondary, true}
   , m_trend_note{"", 14.f, &theme::Theme::text_muted}
   , m_back_button{"Back", std::move(back), BACK_BUTTON_SIZE}
{
   m_title.placeLeft(LEFT, TITLE_TOP);
   m_heatmap_title.placeLeft(LEFT, HEATMAP_TITLE_TOP);
   m_heatmap_note.placeLeftMiddle(LEFT, HEATMAP_NOTE_Y);
   m_slowest_title.placeLeft(LEFT, SECTION_TOP);
   m_trend_title.placeLeft(TREND_LEFT, SECTION_TOP);
   m_back_button.setPosition({LEFT, FOOTER_TOP});
}

void ProgressScreen::show(Progress progress)
{
   m_progress = std::move(progress);
   const auto counted = [](int count, std::string_view noun) {
      return std::format("{} {}{}", count, noun, count == 1 ? "" : "s");
   };
   m_subtitle.setString(
      m_progress.slowest.empty()
         ? "Nothing here yet. Everything you practise is added up on this page."
      : m_progress.sessions == 0
         ? "Everything you have practised so far, added up."
         : std::format(
              "Everything you have practised so far, added up: {} in {}.",
              counted(m_progress.answers, "answer"),
              counted(m_progress.sessions, "session")));
   m_subtitle.placeLeft(LEFT, SUBTITLE_TOP);

   m_slowest.clear();
   const std::size_t count = std::min(m_progress.slowest.size(), MAX_SLOWEST);
   for (std::size_t i = 0; i < count; ++i)
   {
      const Progress::Item& item = m_progress.slowest.at(i);
      const float y = SLOWEST_TOP + 10.f + (static_cast<float>(i) * SLOWEST_ROW_HEIGHT);
      m_slowest.emplace_back(itemLabel(item.name), 17.f, &theme::Theme::text_primary, true)
         .placeLeftMiddle(LEFT, y);
      m_slowest
         .emplace_back(
            std::format("{:.1f} s", item.seconds), 15.f, &theme::Theme::text_secondary)
         .placeLeftMiddle(SLOWEST_TIME_LEFT, y);
   }

   const std::size_t days = std::min(m_progress.days.size(), MAX_DAYS);
   m_trend_note.setString(
      days >= 2
         ? std::format(
              "Your average answer time on each of your last {} practice days. "
              "Lower is quicker.",
              days)
         : "");
   m_trend_note.placeLeft(TREND_LEFT, SLOWEST_TOP - 6.f);
}

void ProgressScreen::mouseMoved(sf::Vector2f pos)
{
   m_back_button.mouseMoved(pos);
}

void ProgressScreen::mouseDown(sf::Vector2f pos)
{
   m_back_button.mouseDown(pos);
}

void ProgressScreen::mouseUp(sf::Vector2f pos)
{
   m_back_button.mouseUp(pos);
}

void ProgressScreen::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
   target.draw(m_title, states);
   target.draw(m_subtitle, states);
   target.draw(m_heatmap_title, states);
   ui::drawHeatmap(target, HEATMAP_AREA, m_progress.places);
   target.draw(m_heatmap_note, states);

   target.draw(m_slowest_title, states);
   if (m_slowest.empty())
   {
      drawMessage(target, "The notes and chords that take you", LEFT, SLOWEST_TOP);
      drawMessage(target, "longest will be listed here.", LEFT, SLOWEST_TOP + 22.f);
   }
   for (const ui::Label& label : m_slowest)
   {
      target.draw(label, states);
   }

   target.draw(m_trend_title, states);
   target.draw(m_trend_note, states);
   drawTrend(target);
   target.draw(m_back_button, states);
}

void ProgressScreen::drawTrend(sf::RenderTarget& target) const
{
   const theme::Theme& theme = theme::current();
   const std::span<const Progress::Day> all{m_progress.days};
   const std::span<const Progress::Day> days =
      all.last(std::min(all.size(), MAX_DAYS));
   if (days.size() < 2)
   {
      // One day is a single dot, which says nothing.
      drawMessage(
         target,
         "Once you have practised on two different days, a chart here",
         TREND_LEFT,
         SLOWEST_TOP);
      drawMessage(
         target,
         "shows how your average answer time changes.",
         TREND_LEFT,
         SLOWEST_TOP + 22.f);
      return;
   }

   // The axis starts at zero and ends on a whole second.
   const float slowest =
      std::ranges::max(days, {}, &Progress::Day::average_seconds).average_seconds;
   const float top_seconds = std::max(std::ceil(slowest), 1.f);
   const float bottom = PLOT.position.y + PLOT.size.y;
   const auto y_of = [&](float seconds) {
      return bottom - (PLOT.size.y * seconds / top_seconds);
   };
   for (const float seconds : {0.f, top_seconds / 2.f, top_seconds})
   {
      sf::RectangleShape grid{{PLOT.size.x, 1.f}};
      grid.setPosition({PLOT.position.x, y_of(seconds)});
      grid.setFillColor(theme.panel_outline);
      target.draw(grid);
      ui::Label label{std::format("{:g} s", seconds), 12.f, &theme::Theme::text_muted};
      label.placeLeftMiddle(TREND_LEFT, y_of(seconds));
      target.draw(label);
   }

   // Days are evenly spaced, however far apart they were.
   const float inset = POINT_RADIUS + POINT_RING;
   const float step = (PLOT.size.x - (2.f * inset)) / static_cast<float>(days.size() - 1);
   const auto point = [&](std::size_t i) {
      return sf::Vector2f{
         PLOT.position.x + inset + (static_cast<float>(i) * step),
         y_of(days[i].average_seconds)};
   };
   for (std::size_t i = 1; i < days.size(); ++i)
   {
      drawSegment(target, point(i - 1), point(i), theme.marker);
   }
   for (std::size_t i = 0; i < days.size(); ++i)
   {
      sf::CircleShape dot{POINT_RADIUS};
      dot.setOrigin({POINT_RADIUS, POINT_RADIUS});
      dot.setPosition(point(i));
      dot.setFillColor(theme.marker);
      dot.setOutlineColor(theme.background);
      dot.setOutlineThickness(POINT_RING);
      target.draw(dot);
   }

   // Only the latest day is labelled with its value.
   const sf::Vector2f last = point(days.size() - 1);
   ui::Label value{
      std::format("{:.1f} s", days.back().average_seconds),
      14.f,
      &theme::Theme::text_primary,
      true};
   value.placeLeftMiddle(last.x + 12.f, last.y);
   target.draw(value);

   ui::Label first_date{shortDate(days.front().date), 12.f, &theme::Theme::text_muted};
   first_date.placeLeft(PLOT.position.x, bottom + 8.f);
   target.draw(first_date);
   ui::Label last_date{shortDate(days.back().date), 12.f, &theme::Theme::text_muted};
   last_date.placeLeft(PLOT.position.x + PLOT.size.x - last_date.width(), bottom + 8.f);
   target.draw(last_date);
}
