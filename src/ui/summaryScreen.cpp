#include "summaryScreen.hpp"

#include "ui/canvas.hpp"
#include "ui/fretboardView.hpp"
#include "ui/theme.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <string_view>
#include <utility>

namespace
{

constexpr float LEFT = ui::CANVAS_MARGIN;
constexpr float WIDTH = ui::CANVAS_SIZE.x - (2.f * LEFT);
constexpr float TITLE_TOP = 32.f;
constexpr float SUBTITLE_TOP = 74.f;
constexpr sf::FloatRect HEATMAP_AREA{{LEFT, 128.f}, {WIDTH, 216.f}};
constexpr float LEGEND_Y = 368.f;
constexpr float FOOTER_TOP = 564.f;
constexpr sf::Vector2f BUTTON_SIZE{200.f, ui::BUTTON_HEIGHT};

// The heatmap has the same scale in every session, so that they compare.
constexpr float FAST_SECONDS = 1.f;
constexpr float SLOW_SECONDS = 5.f;

struct ListLayout
{
   float top;
   std::size_t columns;
   std::size_t rows;
};
constexpr ListLayout NOTE_LIST{.top = 420.f, .columns = 6, .rows = 1};
constexpr ListLayout CHORD_LIST{.top = 140.f, .columns = 2, .rows = 6};
constexpr float LIST_ROW_HEIGHT = 58.f;

sf::Color heatColor(float seconds)
{
   const theme::Theme& theme = theme::current();
   const float heat =
      std::clamp((seconds - FAST_SECONDS) / (SLOW_SECONDS - FAST_SECONDS), 0.f, 1.f);
   const auto mix = [&](std::uint8_t fast, std::uint8_t slow) {
      return static_cast<std::uint8_t>(std::lround(std::lerp(fast, slow, heat)));
   };
   return {
      mix(theme.heat_fast.r, theme.heat_slow.r),
      mix(theme.heat_fast.g, theme.heat_slow.g),
      mix(theme.heat_fast.b, theme.heat_slow.b),
   };
}

} // namespace

SummaryScreen::SummaryScreen(
   std::function<void()> play_again,
   std::function<void()> change_setup)
   : m_title{"", 30.f, &theme::Theme::text_primary, true}
   , m_subtitle{"", 16.f, &theme::Theme::text_secondary}
   , m_list_title{"", 16.f, &theme::Theme::text_secondary, true}
   , m_setup_button{"Change setup", std::move(change_setup), BUTTON_SIZE}
   , m_again_button{
        "Play again", std::move(play_again), BUTTON_SIZE, ui::ButtonStyle::PRIMARY}
{
   m_setup_button.setPosition({LEFT, FOOTER_TOP});
   m_again_button.setPosition({LEFT + WIDTH - BUTTON_SIZE.x, FOOTER_TOP});
}

void SummaryScreen::show(
   const std::string& title,
   const std::string& remark,
   SessionSummary summary,
   bool chords)
{
   m_summary = std::move(summary);
   m_chords = chords;

   m_title.setString(title);
   m_title.placeLeft(LEFT, TITLE_TOP);
   const std::string_view unit = chords ? "chord" : "note";
   std::string subtitle = std::format(
      "{} {}{} answered", m_summary.answers, unit, m_summary.answers == 1 ? "" : "s");
   if (m_summary.answers > 0)
   {
      subtitle += std::format(", {:.1f} seconds on average", m_summary.average_seconds);
   }
   if (m_summary.skipped > 0)
   {
      subtitle += std::format(", {} skipped", m_summary.skipped);
   }
   m_subtitle.setString(subtitle + ". " + remark);
   m_subtitle.placeLeft(LEFT, SUBTITLE_TOP);

   const ListLayout& layout = chords ? CHORD_LIST : NOTE_LIST;
   m_list_title.setString(chords ? "Slowest chords" : "Slowest notes");
   m_list_title.placeLeft(LEFT, layout.top);
   m_list.clear();
   const std::size_t count =
      std::min(m_summary.items.size(), layout.columns * layout.rows);
   for (std::size_t i = 0; i < count; ++i)
   {
      const SessionSummary::Item& item = m_summary.items.at(i);
      const float x = LEFT
         + (static_cast<float>(i / layout.rows) * WIDTH / static_cast<float>(layout.columns));
      const float y =
         layout.top + 34.f + (static_cast<float>(i % layout.rows) * LIST_ROW_HEIGHT);
      m_list.emplace_back(item.name, 20.f, &theme::Theme::text_primary, true)
         .placeLeftMiddle(x, y + 10.f);
      m_list
         .emplace_back(
            std::format("{:.1f} s", item.seconds), 15.f, &theme::Theme::text_secondary)
         .placeLeftMiddle(x, y + 34.f);
   }
}

void SummaryScreen::mouseMoved(sf::Vector2f pos)
{
   m_setup_button.mouseMoved(pos);
   m_again_button.mouseMoved(pos);
}

void SummaryScreen::mouseDown(sf::Vector2f pos)
{
   m_setup_button.mouseDown(pos);
   m_again_button.mouseDown(pos);
}

void SummaryScreen::mouseUp(sf::Vector2f pos)
{
   m_setup_button.mouseUp(pos);
   m_again_button.mouseUp(pos);
}

void SummaryScreen::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
   target.draw(m_title, states);
   target.draw(m_subtitle, states);
   if (not m_chords)
   {
      drawHeatmap(target);
   }
   if (not m_list.empty())
   {
      target.draw(m_list_title, states);
   }
   for (const ui::Label& label : m_list)
   {
      target.draw(label, states);
   }
   target.draw(m_setup_button, states);
   target.draw(m_again_button, states);
}

void SummaryScreen::drawHeatmap(sf::RenderTarget& target) const
{
   std::vector<ui::FretMarker> markers;
   for (const SessionSummary::Place& place : m_summary.places)
   {
      markers.push_back({.place = place.place, .color = heatColor(place.seconds)});
   }
   ui::drawFretboard(target, HEATMAP_AREA, markers);

   // The legend, right-aligned under the last fret.
   constexpr int STEPS = 5;
   constexpr float RADIUS = 8.f;
   constexpr float STEP = 22.f;
   constexpr float DOTS_LEFT = LEFT + WIDTH - 230.f;
   for (int i = 0; i < STEPS; ++i)
   {
      const float seconds = std::lerp(
         FAST_SECONDS, SLOW_SECONDS, static_cast<float>(i) / static_cast<float>(STEPS - 1));
      sf::CircleShape dot{RADIUS};
      dot.setOrigin({RADIUS, RADIUS});
      dot.setPosition({DOTS_LEFT + (static_cast<float>(i) * STEP), LEGEND_Y});
      dot.setFillColor(heatColor(seconds));
      dot.setOutlineColor(theme::current().fret);
      dot.setOutlineThickness(1.f);
      target.draw(dot);
   }
   ui::Label fast{
      std::format("{:.0f} s or less", FAST_SECONDS), 14.f, &theme::Theme::text_muted};
   fast.placeLeftMiddle(DOTS_LEFT - 96.f, LEGEND_Y);
   target.draw(fast);
   ui::Label slow{
      std::format("{:.0f} s or more", SLOW_SECONDS), 14.f, &theme::Theme::text_muted};
   slow.placeLeftMiddle(DOTS_LEFT + (STEPS * STEP) - 4.f, LEGEND_Y);
   target.draw(slow);
}
