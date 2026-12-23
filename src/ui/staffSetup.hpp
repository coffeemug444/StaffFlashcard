#pragma once

#include "game/practiceSelection.hpp"
#include "ui/buttonGroup.hpp"
#include "ui/interactive.hpp"
#include "ui/text.hpp"
#include "ui/widgets.hpp"

#include <SFML/Graphics.hpp>

#include <array>
#include <expected>
#include <functional>
#include <optional>
#include <string>
#include <vector>

// The screen for choosing what to practise.
class StaffSetup : public Interactive
{
public:
   struct Callbacks
   {
      // Receives the exercise and its name from describeExercise().
      std::function<void(Exercise, std::string)> start;
      // Reads the piece in a file of the list, or returns why it cannot be
      // played.
      std::function<std::expected<Piece, std::string>(const std::string&)> load_piece;
      std::function<void()> back;
      std::function<void()> open_tuner;
      std::function<void()> open_progress;
      std::function<void(const PracticeSelection&)> selection_changed;
      std::function<void(const PracticeOptions&)> options_changed;
   };

   StaffSetup(
      const PracticeSelection& selection,
      const PracticeOptions& options,
      Callbacks callbacks);
   // m_pages points to other members.
   StaffSetup(const StaffSetup&) = delete;
   StaffSetup& operator=(const StaffSetup&) = delete;
   StaffSetup(StaffSetup&&) = delete;
   StaffSetup& operator=(StaffSetup&&) = delete;
   ~StaffSetup() override = default;

   // Sets the files to choose a piece from. This replaces the buttons of the
   // list, so it must not be called from a callback of this screen.
   void setPieces(std::vector<std::string> files);

   // Starts with the current selection if it is complete.
   void activate();
   // Shows the page of the mode with this index, if there is one.
   void selectMode(std::size_t mode);
   // Shows the page a number of tabs to the right, or to the left if negative.
   void stepMode(int steps);

   void mouseMoved(sf::Vector2f pos) override;
   void mouseDown(sf::Vector2f pos) override;
   void mouseUp(sf::Vector2f pos) override;
   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
   // The controls and labels that are only shown in one mode.
   struct Page
   {
      std::vector<Interactive*> widgets;
      std::vector<const ui::Label*> labels;
   };

   PracticeSelection readWidgets() const;
   // Explains the option under the mouse, if there is one.
   void drawOptionTooltip(sf::RenderTarget& target) const;
   void updateWidgets();
   // What to say instead of the usual status while choosing a piece, if
   // anything.
   std::optional<std::string> pieceStatus() const;
   const Page& currentPage() const;
   // Calls a member function on every visible widget.
   void forEachWidget(void (Interactive::*handler)(sf::Vector2f), sf::Vector2f pos);

   Callbacks m_callbacks;
   PracticeSelection m_selection;
   PracticeOptions m_options;

   ButtonGroup m_mode_tabs;
   ButtonGroup m_roots;
   ButtonGroup m_scales;
   ButtonGroup m_positions;
   ButtonGroup m_strings;
   ButtonGroup m_chord_qualities;
   ButtonGroup m_chord_positions;
   ButtonGroup m_intervals;
   ButtonGroup m_interval_positions;
   std::vector<std::string> m_piece_files; // all of them; the first ones are listed
   ButtonGroup m_pieces;
   std::string m_piece_error; // why the chosen piece could not be started
   Checkbox m_sharps;
   Checkbox m_flats;
   Checkbox m_top_three_strings;
   Checkbox m_smart;
   Checkbox m_hint_option;
   Checkbox m_sprint;
   Checkbox m_read_ahead;
   Button m_back_button;
   Button m_start_button;
   Button m_tuner_button;
   Button m_progress_button;

   ui::Label m_title;
   ui::Label m_subtitle;
   ui::Label m_root_label;
   ui::Label m_scale_label;
   ui::Label m_position_label;
   ui::Label m_string_label;
   ui::Label m_chord_quality_label;
   ui::Label m_chord_position_label;
   ui::Label m_interval_label;
   ui::Label m_piece_label;
   ui::Label m_accidentals_label;
   ui::Label m_hint;
   ui::Label m_status;
   ui::Label m_keys;

   // Non-owning pointers to the members above, indexed by PracticeMode.
   std::array<Page, PRACTICE_MODE_COUNT> m_pages;
};
