#pragma once

#include "game/practiceSelection.hpp"
#include "screens/pieceList.hpp"
#include "ui/buttonGroup.hpp"
#include "ui/screen.hpp"
#include "ui/text.hpp"
#include "ui/widgets.hpp"

#include <SFML/Graphics.hpp>

#include <array>
#include <cstdint>
#include <expected>
#include <functional>
#include <optional>
#include <string>
#include <vector>

// The screen for choosing what to practise, within one section: the drills, or
// the exercises to play freely.
class StaffSetup : public Screen
{
public:
   struct Callbacks
   {
      // Receives the exercise and its name from describeExercise().
      std::function<void(Exercise, std::string)> start;
      // Reads the piece in a file of the list, or returns why it cannot be
      // played.
      std::function<std::expected<Piece, std::string>(const std::string&)> load_piece;
      // Removes the file of a listed piece. Returns what went wrong, if
      // anything did.
      std::function<std::optional<std::string>(const std::string&)> delete_piece;
      // Gives the file of a listed piece another name, which comes without an
      // extension. Returns the new file name, or what went wrong.
      std::function<std::expected<std::string, std::string>(
         const std::string&, const std::string&)> rename_piece;
      // Asks for scanned sheet music and turns it into a piece.
      std::function<void()> import_piece;
      std::function<void()> back;
      std::function<void(const PracticeSelection&)> selection_changed;
      std::function<void(const PracticeOptions&)> options_changed;
   };

   StaffSetup(
      const PracticeSelection& selection,
      const PracticeOptions& options,
      bool advanced,
      Callbacks callbacks);
   // m_pages points to other members.
   StaffSetup(const StaffSetup&) = delete;
   StaffSetup& operator=(const StaffSetup&) = delete;
   StaffSetup(StaffSetup&&) = delete;
   StaffSetup& operator=(StaffSetup&&) = delete;
   ~StaffSetup() override = default;

   // Sets the files to choose a piece from.
   void setPieces(std::vector<std::string> files);

   // Chooses one of the listed pieces and shows a message about it.
   void choosePiece(const std::string& file, std::string message);
   // Says something about the pieces until the selection changes.
   void showPieceMessage(std::string message);
   // What a running import is doing; nullopt if none runs. Until it has ended
   // no other can be started.
   void setImportProgress(const std::optional<std::string>& progress);

   // Offers every scale and chord quality, or only the basic ones.
   void setAdvanced(bool advanced);

   // Shows the section, with the mode that was last used in it.
   void showSection(PracticeSection section);
   PracticeSection section() const { return sectionOf(m_selection.mode); }

   // Starts with the current selection if it is complete.
   void activate();
   // Shows the page of the tab with this index, if the section has one.
   void selectTab(std::size_t tab);
   // Shows the page a number of tabs to the right, or to the left if negative.
   void stepTab(int steps);
   // Moves the list of pieces down by a number of rows, or up if negative.
   void scrollPieces(int rows);

   // Whether a piece is being renamed. All keys then belong to its name:
   // pass them on with the functions below.
   bool isEditing() const { return m_piece_list.isEditing(); }
   void textEntered(char32_t character) { m_piece_list.textEntered(character); }
   void eraseCharacter() { m_piece_list.eraseCharacter(); }
   // Renames the piece, or leaves it as it was.
   void finishEditing(bool save) { m_piece_list.finishEditing(save); }

   void mouseUp(sf::Vector2f pos) override;
   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
   // The controls and labels that are only shown in one mode.
   struct Page
   {
      std::vector<Interactive*> widgets;
      std::vector<const ui::Label*> labels;
   };

   // The widgets of the current page, and those that every page has.
   std::vector<Interactive*> widgets() override;
   PracticeSelection readWidgets() const;
   // Explains the option under the mouse, if there is one.
   void drawOptionTooltip(sf::RenderTarget& target) const;
   void updateWidgets();
   // Takes over what the list of pieces changed, and says this about it.
   void pieceListChanged(std::string message);
   // What to say instead of the usual status while choosing a piece, if
   // anything.
   std::optional<std::string> pieceStatus() const;
   const Page& currentPage() const;
   const ButtonGroup& tabs() const;
   ButtonGroup& tabs();
   void changeMode(PracticeMode mode);

   Callbacks m_callbacks;
   PracticeSelection m_selection;
   PracticeOptions m_options;

   ButtonGroup m_drill_tabs;
   ButtonGroup m_play_tabs;
   ButtonGroup m_roots;
   ButtonGroup m_scales;
   ButtonGroup m_positions;
   ButtonGroup m_strings;
   ButtonGroup m_chord_qualities;
   ButtonGroup m_chord_positions;
   ButtonGroup m_intervals;
   PieceList m_piece_list;
   std::string m_piece_message; // such as why the chosen piece could not be started
   std::optional<std::string> m_import_progress;
   Button m_import_button;
   Checkbox m_sharps;
   Checkbox m_flats;
   Checkbox m_top_three_strings;
   Checkbox m_hint_option;
   Checkbox m_sprint;
   Button m_back_button;
   Button m_start_button;

   ui::Label m_title;
   ui::Label m_subtitle;
   ui::Label m_root_label;
   ui::Label m_scale_label;
   ui::Label m_position_label;
   ui::Label m_string_label;
   ui::Label m_chord_quality_label;
   ui::Label m_chord_position_label;
   ui::Label m_interval_label;
   ui::Label m_accidentals_label;
   // What to pick, or what the selection includes.
   ui::Label m_status;

   // Non-owning pointers to the members above, indexed by PracticeMode.
   std::array<Page, PRACTICE_MODE_COUNT> m_pages;
};
