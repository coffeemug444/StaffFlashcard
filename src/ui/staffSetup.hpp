#pragma once

#include "music/chords.hpp"
#include "music/types.hpp"
#include "ui/button.hpp"
#include "ui/checkbox.hpp"
#include "ui/toggleButton.hpp"

#include <SFML/Graphics.hpp>

#include <array>
#include <cstdint>
#include <functional>
#include <vector>

class StaffSetup : public sf::Drawable
{
public:
   StaffSetup(
      const std::function<void(const std::vector<NoteSet>&)>& pick_notes,
      const std::function<void()>& go_back,
      const std::function<void(const sf::Vector2f&)>& set_window_size);

   static sf::Vector2f preferredSize();
   sf::Vector2f currentSize() const;

   void mouseMoved(const sf::Vector2f& pos);
   void mouseDown(const sf::Vector2f& pos);
   void mouseUp(const sf::Vector2f& pos);

   // Starts with the current selection if valid. Also used by the Enter key.
   void activate();

   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
   enum class Mode : std::uint8_t
   {
      SCALES = 0,
      POSITIONS = 1,
      STRINGS = 2,
      TRIADS = 3,
      FREEPLAY = 4
   };

   // Uses the 'sharps' and 'flats' checkboxes to filter out raised or lowered notes.
   std::vector<NoteOctave> filterNotes(const std::vector<NoteOctave>& notes) const;

   void setMode(Mode mode);
   void loadSavedSelection();
   void saveSelection() const;
   bool hasSelection() const;
   int selectionCount() const;
   void refreshSelectionState();
   void useSelected();
   void useSelectedScales();
   void useSelectedFreeplay();
   void useSelectedStrings();
   void useSelectedPositions();
   void useSelectedTriads();
   std::vector<NoteSet> generateSelectedChords() const;
   void updateTriadAvailability();

   std::function<void(const std::vector<NoteSet>&)> m_pick_notes;
   std::function<void()> m_go_back;
   std::function<void(const sf::Vector2f&)> m_set_window_size;

   Mode m_mode{Mode::SCALES};

   std::vector<ToggleButton> m_mode_tabs;
   std::vector<ToggleButton> m_root_buttons;
   std::vector<ToggleButton> m_scale_buttons;
   std::vector<ToggleButton> m_position_buttons;
   std::vector<ToggleButton> m_string_buttons;
   std::vector<ToggleButton> m_quality_buttons;
   std::vector<ToggleButton> m_triad_position_buttons;

   Button m_back_button;
   Button m_start_button;
   Checkbox m_sharps_checkbox;
   Checkbox m_flats_checkbox;
   Checkbox m_top_three_strings_checkbox;

   sf::RectangleShape m_panel;

   sf::Text m_title;
   sf::Text m_subtitle;
   sf::Text m_root_label;
   sf::Text m_scale_label;
   sf::Text m_position_label;
   sf::Text m_string_label;
   sf::Text m_triad_quality_label;
   sf::Text m_triad_position_label;
   sf::Text m_accidentals_label;
   sf::Text m_hint_label;
   sf::Text m_status_text;

   // Non-owning pointers for uniform event dispatch and drawing. The widget
   // containers are only populated in the constructor, so pointers stay valid.
   std::vector<Clickable*> m_common_widgets;
   std::array<std::vector<Clickable*>, 5> m_mode_widgets;
};
