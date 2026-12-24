#pragma once

#include "ui/buttonGroup.hpp"
#include "ui/interactive.hpp"
#include "ui/widgets.hpp"

#include <SFML/Graphics.hpp>

#include <cstdint>
#include <expected>
#include <functional>
#include <optional>
#include <string>
#include <vector>

// The pieces to choose one from: a row for each, which holds two small
// buttons to rename and to delete it, and a scroll bar beside the rows if
// there are more than fit. A piece is named by its file, and shown without
// the extension.
class PieceList : public Interactive
{
public:
   struct Callbacks
   {
      // Removes the file of a listed piece. Returns what went wrong, if
      // anything did.
      std::function<std::optional<std::string>(const std::string&)> delete_piece;
      // Gives the file of a listed piece another name, which comes without an
      // extension. Returns the new file name, or what went wrong.
      std::function<std::expected<std::string, std::string>(
         const std::string&, const std::string&)> rename_piece;
      // A piece was deleted or renamed, or could not be: receives what to say
      // about it. The chosen piece may be another one now, or none.
      std::function<void(std::string)> changed;
   };

   // The rows begin at the position, and the list is this wide with its
   // scroll bar.
   PieceList(sf::Vector2f position, float width, Callbacks callbacks);

   // Sets the files to choose from, and the chosen one if it is among them.
   void setFiles(std::vector<std::string> files, const std::string& chosen);
   bool empty() const { return m_files.empty(); }

   // The file of the chosen piece; empty if none is chosen.
   const std::string& chosen() const { return m_chosen; }
   // Chooses a listed piece and brings it into view. Returns false if it is
   // not listed.
   bool choose(const std::string& file);

   // Moves the list down by a number of rows, or up if negative.
   void scroll(int rows);
   // Which of the pieces are in view, such as "1-6 of 14"; empty if all are.
   std::string range() const;

   // Whether a piece is being renamed. All keys then belong to its name:
   // pass them on with the functions below.
   bool isEditing() const { return m_renaming.has_value(); }
   void textEntered(char32_t character);
   void eraseCharacter();
   // Renames the piece, or leaves it as it was.
   void finishEditing(bool save);
   // Leaves a name that is being typed as it was, and takes back a question
   // about deleting.
   void cancel();

   void mouseMoved(sf::Vector2f pos) override;
   void mouseDown(sf::Vector2f pos) override;
   void mouseUp(sf::Vector2f pos) override;
   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
   // What is drawn on a button inside a row.
   enum class Icon : std::uint8_t
   {
      PENCIL,
      BIN,
      TICK,
      CROSS,
      QUESTION // a text that asks whether to delete
   };
   struct RowButton
   {
      Button button;
      Icon icon;
   };

   // Replaces the buttons by those of the rows in view.
   void rebuild();
   void addRowButton(std::size_t row, Icon icon, float left, float width, Action on_click);
   // Checks the row of the chosen piece, if it is in view.
   void checkChosenRow();
   void startRenaming(const std::string& file);
   // Asks first, and deletes when it is asked again.
   void askToDelete(const std::string& file);
   void deletePiece(const std::string& file);
   // Moves the list to where the scroll bar was dragged.
   void dragScrollBar(float y);
   void keepInView(const std::string& file);

   int maxScroll() const;
   std::size_t listed() const; // the number of rows in view
   // How wide the rows are: up to the scroll bar, if they need one.
   float rowWidth() const;
   sf::FloatRect rowBox(std::size_t row) const;
   // Where the first of the two buttons inside a row begins.
   float rowButtonsLeft() const;
   sf::FloatRect scrollTrack() const;
   float scrollThumbHeight() const;
   void drawScrollBar(sf::RenderTarget& target) const;
   void drawNameBeingTyped(sf::RenderTarget& target, sf::RenderStates states) const;

   Callbacks m_callbacks;
   sf::Vector2f m_position;
   float m_width;

   std::vector<std::string> m_files;
   std::string m_chosen;
   int m_scroll{0}; // the first row in view
   ButtonGroup m_rows; // one button per piece in view; the names are drawn over them
   // These lie on top of the buttons of their rows.
   std::vector<RowButton> m_row_buttons;
   std::optional<std::string> m_confirming_delete; // the file that was asked about
   std::optional<std::string> m_renaming; // the file whose name is edited
   std::string m_new_name;
   bool m_dragging_scroll_bar{false};
};
