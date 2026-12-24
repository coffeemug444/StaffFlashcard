#include "pieceList.hpp"

#include "ui/shapes.hpp"
#include "ui/text.hpp"
#include "ui/theme.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <string_view>
#include <utility>

namespace
{

constexpr int ROWS = 6;
constexpr float ROW_HEIGHT = 34.f;
constexpr float ROW_GAP = 6.f;
constexpr float ROW_STEP = ROW_HEIGHT + ROW_GAP;
constexpr float NAME_INSET = 16.f;
constexpr float NAME_SIZE = 20.f;

constexpr float SCROLL_BAR_WIDTH = 8.f;
constexpr float SCROLL_BAR_GAP = 12.f; // between the rows and the bar
constexpr float SCROLL_GRAB_MARGIN = 8.f; // beside the track
constexpr float MIN_SCROLL_THUMB = 28.f;

// The buttons to rename and delete a piece are inside its row, at the right.
constexpr sf::Vector2f ROW_BUTTON_SIZE{32.f, 26.f};
constexpr float ROW_BUTTON_GAP = 4.f;
constexpr float ROW_BUTTON_INSET = (ROW_HEIGHT - ROW_BUTTON_SIZE.y) / 2.f;
constexpr float ICON_SIZE = 20.f;
// The question about deleting takes the place of both.
constexpr float DELETE_QUESTION_WIDTH = 88.f;

constexpr std::size_t MAX_LABEL_LENGTH = 60;
constexpr std::size_t MAX_NAME_BYTES = 80;
// Not allowed in a file name on one system or another.
constexpr std::u32string_view FORBIDDEN_NAME_CHARACTERS = U"/\\:*?\"<>|";

bool continuesCharacter(char byte)
{
   return (static_cast<unsigned char>(byte) & 0xC0) == 0x80; // of UTF-8
}

std::string withoutExtension(const std::string& file)
{
   return file.substr(0, file.rfind('.'));
}

// The file name without its extension, shortened to fit on a button.
std::string pieceLabel(const std::string& file)
{
   std::string label = withoutExtension(file);
   if (label.size() > MAX_LABEL_LENGTH)
   {
      std::size_t length = MAX_LABEL_LENGTH - 3;
      // Do not cut a character in half.
      while (length > 0 and continuesCharacter(label.at(length)))
      {
         --length;
      }
      label = label.substr(0, length) + "...";
   }
   return label;
}

std::string trimmed(const std::string& text)
{
   const std::size_t first = text.find_first_not_of(' ');
   return first == std::string::npos
      ? std::string{}
      : text.substr(first, text.find_last_not_of(' ') - first + 1);
}

} // namespace

PieceList::PieceList(sf::Vector2f position, float width, Callbacks callbacks)
   : m_callbacks{std::move(callbacks)}
   , m_position{position}
   , m_width{width}
   , m_rows{std::vector<std::string>{}, ButtonGroup::Layout{}, ButtonGroup::Choice::SINGLE}
{
   rebuild();
}

void PieceList::setFiles(std::vector<std::string> files, const std::string& chosen)
{
   m_files = std::move(files);
   if (std::ranges::contains(m_files, chosen))
   {
      m_chosen = chosen;
      keepInView(m_chosen);
   }
   else
   {
      m_chosen.clear();
      m_scroll = 0;
   }
   rebuild();
}

bool PieceList::choose(const std::string& file)
{
   if (not std::ranges::contains(m_files, file))
   {
      return false;
   }
   m_chosen = file;
   keepInView(file);
   rebuild();
   return true;
}

void PieceList::scroll(int rows)
{
   m_scroll += rows;
   rebuild();
}

std::string PieceList::range() const
{
   if (maxScroll() == 0)
   {
      return {};
   }
   const auto first = static_cast<std::size_t>(m_scroll);
   return std::format("{}-{} of {}", first + 1, first + listed(), m_files.size());
}

void PieceList::keepInView(const std::string& file)
{
   const int row = static_cast<int>(std::ranges::find(m_files, file) - m_files.begin());
   m_scroll = std::clamp(m_scroll, row - ROWS + 1, row);
}

int PieceList::maxScroll() const
{
   return std::max(static_cast<int>(m_files.size()) - ROWS, 0);
}

std::size_t PieceList::listed() const
{
   const auto first = static_cast<std::size_t>(m_scroll);
   return std::min<std::size_t>(m_files.size() - std::min(m_files.size(), first), ROWS);
}

sf::FloatRect PieceList::scrollTrack() const
{
   return {
      {m_position.x + m_width - SCROLL_BAR_WIDTH, m_position.y},
      {SCROLL_BAR_WIDTH, (static_cast<float>(ROWS) * ROW_STEP) - ROW_GAP}};
}

float PieceList::scrollThumbHeight() const
{
   return std::max(
      scrollTrack().size.y * static_cast<float>(ROWS) / static_cast<float>(ROWS + maxScroll()),
      MIN_SCROLL_THUMB);
}

float PieceList::rowWidth() const
{
   const float right =
      maxScroll() > 0 ? scrollTrack().position.x - SCROLL_BAR_GAP : m_position.x + m_width;
   return right - m_position.x;
}

sf::FloatRect PieceList::rowBox(std::size_t row) const
{
   return {
      {m_position.x, m_position.y + (static_cast<float>(row) * ROW_STEP)},
      {rowWidth(), ROW_HEIGHT}};
}

float PieceList::rowButtonsLeft() const
{
   return m_position.x + rowWidth() - ROW_BUTTON_INSET - (2.f * ROW_BUTTON_SIZE.x)
      - ROW_BUTTON_GAP;
}

void PieceList::rebuild()
{
   m_scroll = std::clamp(m_scroll, 0, maxScroll());
   const float width = rowWidth();
   m_rows = ButtonGroup{
      std::vector<std::string>(listed()),
      {
         .center_x = m_position.x + (width / 2.f),
         .top = m_position.y,
         .button_size = {width, ROW_HEIGHT},
         .gap = ROW_GAP,
         .columns = 1,
      },
      ButtonGroup::Choice::SINGLE};
   checkChosenRow();

   m_row_buttons.clear();
   const float first = rowButtonsLeft();
   const float second = first + ROW_BUTTON_SIZE.x + ROW_BUTTON_GAP;
   for (std::size_t row = 0; row < listed(); ++row)
   {
      const std::string& file = m_files.at(static_cast<std::size_t>(m_scroll) + row);
      if (m_renaming == file)
      {
         addRowButton(row, Icon::TICK, first, ROW_BUTTON_SIZE.x, [this] { finishEditing(true); });
         addRowButton(row, Icon::CROSS, second, ROW_BUTTON_SIZE.x, [this] { finishEditing(false); });
      }
      else if (m_confirming_delete == file)
      {
         addRowButton(
            row,
            Icon::QUESTION,
            second + ROW_BUTTON_SIZE.x - DELETE_QUESTION_WIDTH,
            DELETE_QUESTION_WIDTH,
            [this, file] { deletePiece(file); });
      }
      else
      {
         addRowButton(
            row, Icon::PENCIL, first, ROW_BUTTON_SIZE.x, [this, file] { startRenaming(file); });
         addRowButton(
            row, Icon::BIN, second, ROW_BUTTON_SIZE.x, [this, file] { askToDelete(file); });
      }
   }
}

void PieceList::addRowButton(
   std::size_t row, Icon icon, float left, float width, Action on_click)
{
   const bool question = icon == Icon::QUESTION;
   RowButton& added = m_row_buttons.emplace_back(
      Button{
         question ? "Delete?" : "",
         std::move(on_click),
         sf::Vector2f{width, ROW_BUTTON_SIZE.y},
         question ? ui::ButtonStyle::DANGER
            : icon == Icon::TICK ? ui::ButtonStyle::PRIMARY
            : ui::ButtonStyle::STANDARD},
      icon);
   added.button.setPosition({left, rowBox(row).position.y + ROW_BUTTON_INSET});
}

void PieceList::checkChosenRow()
{
   const auto chosen = std::ranges::find(m_files, m_chosen);
   const auto index = static_cast<std::size_t>(chosen - m_files.begin());
   const auto first = static_cast<std::size_t>(m_scroll);
   const bool in_view = chosen != m_files.end() and index >= first and index < first + ROWS;
   m_rows.select(in_view ? std::optional{index - first} : std::nullopt);
}

void PieceList::startRenaming(const std::string& file)
{
   m_confirming_delete.reset();
   m_renaming = file;
   m_new_name = withoutExtension(file);
   rebuild();
}

void PieceList::askToDelete(const std::string& file)
{
   m_renaming.reset();
   m_confirming_delete = file;
   rebuild();
}

void PieceList::deletePiece(const std::string& file)
{
   m_confirming_delete.reset();
   std::string message;
   if (const std::optional<std::string> error = m_callbacks.delete_piece(file))
   {
      message = *error;
   }
   else
   {
      std::erase(m_files, file);
      message = "Deleted " + pieceLabel(file) + ".";
      if (m_chosen == file)
      {
         m_chosen.clear();
      }
   }
   rebuild();
   m_callbacks.changed(std::move(message));
}

void PieceList::textEntered(char32_t character)
{
   if (not m_renaming.has_value() or character < U' ' or character == 0x7F
       or FORBIDDEN_NAME_CHARACTERS.contains(character))
   {
      return;
   }
   const auto bytes = sf::String{character}.toUtf8();
   if (m_new_name.size() + bytes.size() <= MAX_NAME_BYTES)
   {
      m_new_name.append(bytes.begin(), bytes.end());
   }
}

void PieceList::eraseCharacter()
{
   // A whole character, which may be several bytes.
   while (not m_new_name.empty())
   {
      const char byte = m_new_name.back();
      m_new_name.pop_back();
      if (not continuesCharacter(byte))
      {
         break;
      }
   }
}

void PieceList::finishEditing(bool save)
{
   if (not m_renaming.has_value())
   {
      return;
   }
   const std::string file = *m_renaming;
   const std::string name = trimmed(m_new_name);
   std::optional<std::string> message;
   if (save and name != withoutExtension(file))
   {
      const std::expected<std::string, std::string> renamed = m_callbacks.rename_piece(file, name);
      if (not renamed.has_value())
      {
         // The name stays open, to be changed.
         m_callbacks.changed(renamed.error());
         return;
      }
      std::ranges::replace(m_files, file, *renamed);
      std::ranges::sort(m_files);
      if (m_chosen == file)
      {
         m_chosen = *renamed;
      }
      keepInView(*renamed); // at its new place
      message = "Renamed to " + pieceLabel(*renamed) + ".";
   }
   m_renaming.reset();
   rebuild();
   if (message.has_value())
   {
      m_callbacks.changed(*std::move(message));
   }
}

void PieceList::cancel()
{
   m_renaming.reset();
   m_confirming_delete.reset();
   rebuild();
}

void PieceList::dragScrollBar(float y)
{
   const int most = maxScroll();
   const sf::FloatRect track = scrollTrack();
   const float thumb = scrollThumbHeight();
   const float share = (y - track.position.y - (thumb / 2.f)) / (track.size.y - thumb);
   const int row = std::clamp(static_cast<int>(std::round(share * static_cast<float>(most))), 0, most);
   if (row != m_scroll)
   {
      m_scroll = row;
      rebuild();
   }
}

void PieceList::mouseMoved(sf::Vector2f pos)
{
   m_rows.mouseMoved(pos);
   for (RowButton& row_button : m_row_buttons)
   {
      row_button.button.mouseMoved(pos);
   }
   if (m_dragging_scroll_bar)
   {
      dragScrollBar(pos.y);
   }
}

void PieceList::mouseDown(sf::Vector2f pos)
{
   m_rows.mouseDown(pos);
   for (RowButton& row_button : m_row_buttons)
   {
      row_button.button.mouseDown(pos);
   }
   const sf::FloatRect track = scrollTrack();
   const sf::FloatRect grab{
      track.position - sf::Vector2f{SCROLL_GRAB_MARGIN, 0.f},
      track.size + sf::Vector2f{2.f * SCROLL_GRAB_MARGIN, 0.f}};
   if (grab.contains(pos) and maxScroll() > 0)
   {
      m_dragging_scroll_bar = true;
      dragScrollBar(pos.y);
   }
}

void PieceList::mouseUp(sf::Vector2f pos)
{
   m_dragging_scroll_bar = false;
   m_rows.mouseUp(pos);
   // What the buttons inside the rows do replaces them, so it is done after
   // all of them have seen the click.
   std::vector<Action> actions;
   for (RowButton& row_button : m_row_buttons)
   {
      row_button.button.mouseUp(pos);
      row_button.button.takeClicks(actions);
   }
   if (not actions.empty())
   {
      // The button was clicked, not the row beneath it.
      checkChosenRow();
      for (const Action& action : actions)
      {
         action();
      }
      return;
   }

   if (const std::optional<std::size_t> row = m_rows.selected())
   {
      m_chosen = m_files.at(static_cast<std::size_t>(m_scroll) + *row);
   }
   // Any other click takes back a question about deleting.
   if (m_confirming_delete.has_value())
   {
      m_confirming_delete.reset();
      rebuild();
   }
}

void PieceList::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
   target.draw(m_rows, states);
   for (std::size_t row = 0; row < listed(); ++row)
   {
      ui::Label name{
         pieceLabel(m_files.at(static_cast<std::size_t>(m_scroll) + row)),
         NAME_SIZE,
         &theme::Theme::text_primary};
      name.placeLeftMiddle(m_position.x + NAME_INSET, rowBox(row).getCenter().y);
      // In the colour of the button below it, which is light while it is chosen.
      name.drawIn(target, states, m_rows.textColor(row));
   }
   for (const RowButton& row_button : m_row_buttons)
   {
      target.draw(row_button.button, states);
      const sf::FloatRect box{
         row_button.button.bounds().getCenter() - sf::Vector2f{ICON_SIZE, ICON_SIZE} / 2.f,
         {ICON_SIZE, ICON_SIZE}};
      const sf::Color color = theme::current().text_primary;
      switch (row_button.icon)
      {
      case Icon::PENCIL: ui::drawPencil(target, box, color); break;
      case Icon::BIN: ui::drawBin(target, box, color); break;
      case Icon::TICK: ui::drawTick(target, box, color); break;
      case Icon::CROSS: ui::drawCross(target, box, color); break;
      case Icon::QUESTION: break; // it has a text
      }
   }
   drawScrollBar(target);
   drawNameBeingTyped(target, states);
}

void PieceList::drawScrollBar(sf::RenderTarget& target) const
{
   const int most = maxScroll();
   if (most == 0)
   {
      return;
   }
   const theme::Theme& theme = theme::current();
   const sf::FloatRect track = scrollTrack();
   const float radius = track.size.x / 2.f;
   ui::drawRoundedRect(target, track, theme.panel_outline, sf::Color::Transparent, radius);
   const float thumb = scrollThumbHeight();
   const float top = track.position.y
      + ((track.size.y - thumb) * static_cast<float>(m_scroll) / static_cast<float>(most));
   ui::drawRoundedRect(
      target,
      {{track.position.x, top}, {track.size.x, thumb}},
      m_dragging_scroll_bar ? theme.text_secondary : theme.text_muted,
      sf::Color::Transparent,
      radius);
}

// In place of the piece's button.
void PieceList::drawNameBeingTyped(sf::RenderTarget& target, sf::RenderStates states) const
{
   const auto renamed =
      m_renaming.has_value() ? std::ranges::find(m_files, *m_renaming) : m_files.end();
   const auto index = static_cast<std::size_t>(renamed - m_files.begin());
   const auto first = static_cast<std::size_t>(m_scroll);
   if (renamed == m_files.end() or index < first or index >= first + ROWS)
   {
      return;
   }
   const theme::Theme& theme = theme::current();
   // Up to the buttons that save and cancel.
   sf::FloatRect box = rowBox(index - first);
   box.size.x = rowButtonsLeft() - ROW_BUTTON_GAP - m_position.x;
   ui::drawRoundedRect(target, box, theme.background, theme.glow);
   ui::Label name{m_new_name + "|", NAME_SIZE, &theme::Theme::text_primary};
   name.placeLeftMiddle(box.position.x + NAME_INSET, box.getCenter().y);
   target.draw(name, states);
}
