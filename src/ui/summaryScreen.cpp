#include "summaryScreen.hpp"

#include "game/practiceHistory.hpp"
#include "ui/canvas.hpp"
#include "ui/fretboardView.hpp"
#include "ui/theme.hpp"

#include <algorithm>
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
constexpr float FOOTER_TOP = 564.f;
constexpr sf::Vector2f BUTTON_SIZE{200.f, ui::BUTTON_HEIGHT};

struct ListLayout
{
   float top;
   std::size_t columns;
   std::size_t rows;
};
constexpr ListLayout NOTE_LIST{.top = 420.f, .columns = 6, .rows = 1};
// Chords are listed on the left half, beside the diagram of the slowest one.
constexpr ListLayout CHORD_LIST{.top = 140.f, .columns = 1, .rows = 6};
constexpr float DIAGRAM_LEFT = LEFT + (WIDTH / 2.f);
constexpr sf::FloatRect DIAGRAM_AREA{{DIAGRAM_LEFT, 218.f}, {WIDTH / 2.f, 150.f}};
constexpr float LIST_ROW_HEIGHT = 58.f;

} // namespace

SummaryScreen::SummaryScreen(
   std::function<void()> play_again,
   std::function<void()> change_setup)
   : m_title{"", 30.f, &theme::Theme::text_primary, true}
   , m_subtitle{"", 16.f, &theme::Theme::text_secondary}
   , m_list_title{"", 16.f, &theme::Theme::text_secondary, true}
   , m_diagram_title{"", 20.f, &theme::Theme::text_primary, true}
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
   std::string_view unit)
{
   const bool chords = unit != "note";
   m_summary = std::move(summary);
   m_chords = chords;

   m_title.setString(title);
   m_title.placeLeft(LEFT, TITLE_TOP);
   std::string subtitle = std::format(
      "{} {}{} answered", m_summary.answers, unit, m_summary.answers == 1 ? "" : "s");
   if (m_summary.answers > 0)
   {
      subtitle += std::format(", {:.1f} seconds on average", m_summary.average_seconds);
   }
   if (m_summary.mistakes > 0)
   {
      subtitle += std::format(", {} missed", m_summary.mistakes);
   }
   m_subtitle.setString(subtitle + ". " + remark);
   m_subtitle.placeLeft(LEFT, SUBTITLE_TOP);

   const ListLayout& layout = chords ? CHORD_LIST : NOTE_LIST;
   m_list_title.setString(std::format("Slowest {}s", unit));
   m_list_title.placeLeft(LEFT, layout.top);
   if (chords and not m_summary.items.empty())
   {
      m_diagram_title.setString(
         std::format("Your slowest: {}", m_summary.items.front().name));
      m_diagram_title.placeLeft(DIAGRAM_LEFT, layout.top + 34.f);
   }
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
      m_list.emplace_back(itemLabel(item.name), 20.f, &theme::Theme::text_primary, true)
         .placeLeftMiddle(x, y + 10.f);
      std::string detail = std::format("{:.1f} s", item.seconds);
      if (item.mistakes > 0)
      {
         detail += std::format(", {} missed", item.mistakes);
      }
      m_list.emplace_back(detail, 15.f, &theme::Theme::text_secondary)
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
      ui::drawHeatmap(target, HEATMAP_AREA, m_summary.places);
   }
   else if (not m_summary.items.empty())
   {
      target.draw(m_diagram_title, states);
      std::vector<ui::FretMarker> markers;
      for (const FretPlace& place : m_summary.items.front().places)
      {
         markers.push_back({.place = place, .color = theme::current().marker});
      }
      ui::drawFretboard(target, DIAGRAM_AREA, markers);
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
