#pragma once

#include "music/types.hpp"
#include "ui/button.hpp"
#include "ui/checkbox.hpp"
#include "ui/toggleButton.hpp"

#include <SFML/Graphics.hpp>

#include <functional>
#include <vector>

class StaffSetup : public sf::Drawable
{
public:
   explicit StaffSetup(const std::function<void(const std::vector<NoteSet>&)>& pick_notes);

   void mouseMoved(const sf::Vector2f& pos);
   void mouseDown(const sf::Vector2f& pos);
   void mouseUp(const sf::Vector2f& pos);

   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
   // Uses the 'sharps' and 'flats' checkboxes to filter out raised or lowered notes.
   std::vector<NoteOctave> filterNotes(const std::vector<NoteOctave>& notes) const;

   void useSelectedScales();
   void useSelectedStrings();
   void useSelectedPositions();

   std::function<void(const std::vector<NoteSet>&)> m_pick_notes;

   std::vector<ToggleButton> m_root_buttons;
   std::vector<ToggleButton> m_scale_buttons;
   std::vector<ToggleButton> m_position_buttons;
   std::vector<ToggleButton> m_string_buttons;

   Button m_scale_go_button;
   Button m_position_go_button;
   Button m_string_go_button;
   Checkbox m_sharps_checkbox;
   Checkbox m_flats_checkbox;

   sf::Text m_root_label;
   sf::Text m_scale_label;
   sf::Text m_position_label;
   sf::Text m_string_label;

   // Non-owning pointers for uniform event dispatch and drawing. The widget
   // containers are only populated in the constructor, so pointers stay valid.
   std::vector<Clickable*> m_widgets;
};
