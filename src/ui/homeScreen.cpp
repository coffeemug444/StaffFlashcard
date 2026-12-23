#include "homeScreen.hpp"

#include "ui/canvas.hpp"
#include "ui/shapes.hpp"
#include "ui/theme.hpp"
#include "ui/tooltip.hpp"

#include <string_view>
#include <utility>

namespace
{

constexpr float LEFT = ui::CANVAS_MARGIN;
constexpr float WIDTH = ui::CANVAS_SIZE.x - (2.f * LEFT);
constexpr float TITLE_TOP = 32.f;
constexpr float SUBTITLE_TOP = 74.f;

constexpr float CARD_GAP = 20.f;
constexpr float CARD_TOP = 128.f;
constexpr sf::Vector2f CARD_SIZE{(WIDTH - CARD_GAP) / 2.f, 230.f};
constexpr float CARD_PADDING = 28.f;
constexpr float CARD_TITLE_TOP = 28.f;
constexpr float CARD_TEXT_TOP = 82.f;
constexpr float CARD_LINE_HEIGHT = 26.f;

constexpr float TOOLS_TOP = 386.f;
constexpr sf::Vector2f TOOL_SIZE{130.f, 38.f};
constexpr float TOOL_GAP = 10.f;
constexpr std::size_t TOOL_COUNT = 5;
// The option stands right of the tools, in line with them.
constexpr float CHECKBOX_SIZE = 26.f;
constexpr sf::Vector2f ADVANCED_POSITION{
   LEFT + (static_cast<float>(TOOL_COUNT) * (TOOL_SIZE.x + TOOL_GAP)) + 14.f,
   TOOLS_TOP + ((TOOL_SIZE.y - CHECKBOX_SIZE) / 2.f)};
constexpr float TOOLTIP_GAP = 8.f;
constexpr std::string_view ADVANCED_TOOLTIP =
   "Adds the modes and other minor scales, and diminished, augmented and 7th chords.";

constexpr sf::FloatRect KEYS_PANEL{{LEFT, 446.f}, {WIDTH, 164.f}};
constexpr float KEYS_PADDING = 34.f;
constexpr float KEY_LINE_HEIGHT = 24.f;
constexpr float KEY_COLUMN_WIDTH = WIDTH / 2.f;
constexpr std::size_t KEYS_PER_COLUMN = 5;
constexpr float KEY_NAME_WIDTH = 120.f;

struct CardSpec
{
   std::string_view title;
   std::array<std::string_view, 4> lines;
};

// Indexed by PracticeSection.
constexpr std::array<CardSpec, PRACTICE_SECTION_COUNT> CARDS = {{
   {"Drill",
    {"Flashcards for the fretboard: you are shown",
     "a note, a chord or an interval and play it.",
     "",
     "Scales, positions, strings, chords, intervals"}},
   {"Play",
    {"Play a piece from its first note to its last,",
     "or play freely and see your notes on the staff.",
     "",
     "Pieces, freeplay"}},
}};

struct KeySpec
{
   std::string_view key;
   std::string_view does;
};

constexpr std::array<KeySpec, 10> KEYS = {{
   {"1, 2", "Drill or Play, from this screen"},
   {"1-4, arrows", "Choose the exercise"},
   {"Enter", "Start; while practising, skip a note"},
   {"Backspace", "Go back, or finish the exercise"},
   {"Up, Down", "Scroll the list of pieces"},
   {"T, P", "Tuner and progress"},
   {"L", "Light or dark"},
   {"F1", "Show or hide these keys"},
   {"F11", "Fullscreen"},
   {"Escape", "Close"},
}};

} // namespace

HomeScreen::HomeScreen(bool advanced, Callbacks callbacks)
   : m_callbacks{std::move(callbacks)}
   , m_title{"Staff Flashcard", 30.f, &theme::Theme::text_primary, true}
   , m_subtitle{"What would you like to do?", 16.f, &theme::Theme::text_secondary}
   , m_cards{{
        {.button = Button{
            "", [this] { m_callbacks.open_section(PracticeSection::DRILL); }, CARD_SIZE},
         .title = {CARDS[0].title, 26.f, &theme::Theme::text_title, true},
         .lines = {}},
        {.button = Button{
            "", [this] { m_callbacks.open_section(PracticeSection::PLAY); }, CARD_SIZE},
         .title = {CARDS[1].title, 26.f, &theme::Theme::text_title, true},
         .lines = {}},
     }}
   , m_advanced{"Advanced mode"}
{
   m_title.placeLeft(LEFT, TITLE_TOP);
   m_subtitle.placeLeft(LEFT, SUBTITLE_TOP);

   for (std::size_t i = 0; i < m_cards.size(); ++i)
   {
      Card& card = m_cards.at(i);
      const sf::Vector2f corner{
         LEFT + (static_cast<float>(i) * (CARD_SIZE.x + CARD_GAP)), CARD_TOP};
      card.button.setPosition(corner);
      card.title.placeLeft(corner.x + CARD_PADDING, corner.y + CARD_TITLE_TOP);
      float top = corner.y + CARD_TEXT_TOP;
      const auto& lines = CARDS.at(i).lines;
      for (std::size_t line = 0; line < lines.size(); ++line)
      {
         // The last line lists the exercises.
         const bool last = line + 1 == lines.size();
         ui::Label& label = card.lines.emplace_back(
            lines.at(line),
            16.f,
            last ? &theme::Theme::text_muted : &theme::Theme::text_secondary);
         label.placeLeft(corner.x + CARD_PADDING, top);
         top += CARD_LINE_HEIGHT;
      }
   }

   const auto add_tool = [this](const char* text, std::function<void()> on_click) {
      Button& tool = m_tools.emplace_back(text, std::move(on_click), TOOL_SIZE);
      tool.setPosition({
         LEFT + (static_cast<float>(m_tools.size() - 1) * (TOOL_SIZE.x + TOOL_GAP)),
         TOOLS_TOP,
      });
   };
   m_tools.reserve(TOOL_COUNT);
   add_tool("Tuner", [this] { m_callbacks.open_tuner(); });
   add_tool("Progress", [this] { m_callbacks.open_progress(); });
   add_tool("Audio input", [this] { m_callbacks.open_audio_setup(); });
   add_tool("Theme", [this] { m_callbacks.toggle_theme(); });
   add_tool("Keys", [this] { toggleKeys(); });
   m_advanced.setPosition(ADVANCED_POSITION);
   m_advanced.setChecked(advanced);

   for (std::size_t i = 0; i < KEYS.size(); ++i)
   {
      const sf::Vector2f corner{
         KEYS_PANEL.position.x + KEYS_PADDING
            + (static_cast<float>(i / KEYS_PER_COLUMN) * KEY_COLUMN_WIDTH),
         KEYS_PANEL.position.y + KEYS_PADDING
            + (static_cast<float>(i % KEYS_PER_COLUMN) * KEY_LINE_HEIGHT)};
      m_keys.emplace_back(KEYS.at(i).key, 14.f, &theme::Theme::text_primary, true)
         .placeLeftMiddle(corner.x, corner.y);
      m_keys.emplace_back(KEYS.at(i).does, 14.f, &theme::Theme::text_secondary)
         .placeLeftMiddle(corner.x + KEY_NAME_WIDTH, corner.y);
   }
}

void HomeScreen::forEachButton(void (Interactive::*handler)(sf::Vector2f), sf::Vector2f pos)
{
   for (Card& card : m_cards)
   {
      (card.button.*handler)(pos);
   }
   for (Button& tool : m_tools)
   {
      (tool.*handler)(pos);
   }
   (m_advanced.*handler)(pos);
}

void HomeScreen::mouseMoved(sf::Vector2f pos)
{
   forEachButton(&Interactive::mouseMoved, pos);
}

void HomeScreen::mouseDown(sf::Vector2f pos)
{
   forEachButton(&Interactive::mouseDown, pos);
}

void HomeScreen::mouseUp(sf::Vector2f pos)
{
   const bool was_advanced = m_advanced.checked();
   forEachButton(&Interactive::mouseUp, pos);
   if (m_advanced.checked() != was_advanced)
   {
      m_callbacks.set_advanced(m_advanced.checked());
   }
}

void HomeScreen::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
   target.draw(m_title, states);
   target.draw(m_subtitle, states);
   for (const Card& card : m_cards)
   {
      target.draw(card.button, states);
      target.draw(card.title, states);
      for (const ui::Label& line : card.lines)
      {
         target.draw(line, states);
      }
   }
   for (const Button& tool : m_tools)
   {
      target.draw(tool, states);
   }
   target.draw(m_advanced, states);
   if (m_show_keys)
   {
      const theme::Theme& theme = theme::current();
      ui::drawRoundedRect(target, KEYS_PANEL, theme.panel_fill, theme.panel_outline);
      for (const ui::Label& key : m_keys)
      {
         target.draw(key, states);
      }
   }
   if (m_advanced.hovered())
   {
      const sf::FloatRect option = m_advanced.bounds();
      ui::drawTooltip(
         target,
         {option.position.x, option.position.y + option.size.y + TOOLTIP_GAP},
         ADVANCED_TOOLTIP);
   }
}
