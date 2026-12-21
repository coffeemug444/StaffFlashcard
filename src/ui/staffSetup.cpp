#include "staffSetup.hpp"

#include "ui/font.hpp"

#include <array>
#include <ranges>
#include <string>

namespace
{

constexpr std::array<int, 4> ALL_OCTAVES = {0, 1, 2, 3};
constexpr std::array<const char*, 6> STRING_NAMES = {"E", "A", "D", "G", "B", "e"};

struct RootSpec
{
   Note note;
   const char* label;
};

// One spelling per pitch class, chosen so Major, Minor, and both Pentatonic
// scales never require double sharps or flats.
constexpr std::array<RootSpec, 12> ROOTS = {{
   {Note::C, "C"},
   {Note::Cs, "C#"},
   {Note::D, "D"},
   {Note::Eb, "Eb"},
   {Note::E, "E"},
   {Note::F, "F"},
   {Note::Fs, "F#"},
   {Note::G, "G"},
   {Note::Ab, "Ab"},
   {Note::A, "A"},
   {Note::Bb, "Bb"},
   {Note::B, "B"},
}};

struct ScaleSpec
{
   Key key;
   const char* label;
   const char* name;
};

constexpr std::array<ScaleSpec, 4> SCALES = {{
   {Key::MAJOR, "Major", "major"},
   {Key::MINOR, "Minor", "minor"},
   {Key::MAJOR_PENTATONIC, "Major Pentatonic", "major pentatonic"},
   {Key::MINOR_PENTATONIC, "Minor Pentatonic", "minor pentatonic"},
}};

constexpr float LAYOUT_MARGIN = 15.f;
constexpr float ROW_HEIGHT = ui::BUTTON_HEIGHT + ui::BUTTON_GAP;
constexpr float CONTROL_X = 140.f;
constexpr float ROOT_BUTTON_WIDTH = 38.f;
constexpr float ROOT_BUTTON_GAP = 6.f;
constexpr float POSITION_BUTTON_WIDTH = 50.f;
constexpr float STRING_BUTTON_WIDTH = ui::BUTTON_HEIGHT;
constexpr float STRING_BUTTON_STEP = STRING_BUTTON_WIDTH + ui::BUTTON_GAP;
constexpr float CHECKBOX_X = 560.f;
constexpr int POSITION_COLUMNS = 3;
constexpr int POSITION_ROWS = 3;

void alignLabelToRow(sf::Text& label, float x, float row_top)
{
   const sf::FloatRect bounds = label.getGlobalBounds();
   label.setPosition({
      x,
      row_top + ((ui::BUTTON_HEIGHT - bounds.size.y) / 2.f) - bounds.position.y,
   });
}

} // namespace

StaffSetup::StaffSetup(const std::function<void(const std::vector<NoteSet>&)>& pick_notes)
   : m_pick_notes{pick_notes}
   , m_scale_go_button{"->", std::bind(&StaffSetup::useSelectedScales, this),
                       {ui::BUTTON_HEIGHT, ui::BUTTON_HEIGHT}}
   , m_position_go_button{"->", std::bind(&StaffSetup::useSelectedPositions, this),
                          {ui::BUTTON_HEIGHT, ui::BUTTON_HEIGHT}}
   , m_string_go_button{"->", std::bind(&StaffSetup::useSelectedStrings, this),
                        {ui::BUTTON_HEIGHT, ui::BUTTON_HEIGHT}}
   , m_sharps_checkbox{"Sharps"}
   , m_flats_checkbox{"Flats"}
   , m_root_label{ui::font(), "Root: "}
   , m_scale_label{ui::font(), "Scale: "}
   , m_position_label{ui::font(), "Position: "}
   , m_string_label{ui::font(), "String: "}
{
   const float control_x = LAYOUT_MARGIN + CONTROL_X;
   float row_top = LAYOUT_MARGIN;

   alignLabelToRow(m_root_label, LAYOUT_MARGIN, row_top);
   m_root_buttons.reserve(ROOTS.size());
   for (std::size_t i = 0; i < ROOTS.size(); ++i)
   {
      m_root_buttons.emplace_back(
         ROOTS.at(i).label, sf::Vector2f{ROOT_BUTTON_WIDTH, ui::BUTTON_HEIGHT});
      m_root_buttons.back().setPosition({
         control_x + (static_cast<float>(i) * (ROOT_BUTTON_WIDTH + ROOT_BUTTON_GAP)),
         row_top,
      });
   }

   row_top += ROW_HEIGHT;
   alignLabelToRow(m_scale_label, LAYOUT_MARGIN, row_top);
   m_scale_buttons.reserve(SCALES.size());
   float scale_x = control_x;
   for (const ScaleSpec& scale : SCALES)
   {
      m_scale_buttons.emplace_back(scale.label);
      m_scale_buttons.back().setPosition({scale_x, row_top});
      scale_x += m_scale_buttons.back().getSize().x + ui::BUTTON_GAP;
   }
   m_scale_go_button.setPosition({scale_x, row_top});

   row_top += ROW_HEIGHT;
   const float position_top = row_top;
   alignLabelToRow(m_position_label, LAYOUT_MARGIN, position_top);

   m_position_buttons.reserve(FRET_POSITION_NAMES.size());
   for (std::size_t i = 0; i < FRET_POSITION_NAMES.size(); ++i)
   {
      m_position_buttons.emplace_back(
         std::string{FRET_POSITION_NAMES.at(i)},
         sf::Vector2f{POSITION_BUTTON_WIDTH, ui::BUTTON_HEIGHT});
      const auto col = static_cast<int>(i) % POSITION_COLUMNS;
      const auto row = static_cast<int>(i) / POSITION_COLUMNS;
      m_position_buttons.back().setPosition({
         control_x
            + (static_cast<float>(col) * (POSITION_BUTTON_WIDTH + ui::BUTTON_GAP)),
         position_top + (static_cast<float>(row) * ROW_HEIGHT),
      });
   }

   m_position_go_button.setPosition({
      control_x
         + (static_cast<float>(POSITION_COLUMNS) * (POSITION_BUTTON_WIDTH + ui::BUTTON_GAP)),
      position_top + ROW_HEIGHT,
   });

   const float string_top =
      position_top + (static_cast<float>(POSITION_ROWS) * ROW_HEIGHT);
   alignLabelToRow(m_string_label, LAYOUT_MARGIN, string_top);

   m_string_buttons.reserve(STRING_NAMES.size());
   for (std::size_t i = 0; i < STRING_NAMES.size(); ++i)
   {
      m_string_buttons.emplace_back(
         STRING_NAMES.at(i), sf::Vector2f{STRING_BUTTON_WIDTH, ui::BUTTON_HEIGHT});
      m_string_buttons.back().setPosition({
         control_x + (static_cast<float>(i) * STRING_BUTTON_STEP),
         string_top,
      });
   }

   m_string_go_button.setPosition({
      control_x + (static_cast<float>(STRING_NAMES.size()) * STRING_BUTTON_STEP),
      string_top,
   });

   m_sharps_checkbox.setPosition({LAYOUT_MARGIN + CHECKBOX_X, position_top});
   m_flats_checkbox.setPosition({LAYOUT_MARGIN + CHECKBOX_X, position_top + ROW_HEIGHT});

   m_widgets.reserve(
      m_root_buttons.size() + m_scale_buttons.size() + m_position_buttons.size()
      + m_string_buttons.size() + 5);
   for (ToggleButton& button : m_root_buttons)
   {
      m_widgets.push_back(&button);
   }
   for (ToggleButton& button : m_scale_buttons)
   {
      m_widgets.push_back(&button);
   }
   m_widgets.push_back(&m_scale_go_button);
   for (ToggleButton& button : m_position_buttons)
   {
      m_widgets.push_back(&button);
   }
   m_widgets.push_back(&m_position_go_button);
   for (ToggleButton& button : m_string_buttons)
   {
      m_widgets.push_back(&button);
   }
   m_widgets.push_back(&m_string_go_button);
   m_widgets.push_back(&m_sharps_checkbox);
   m_widgets.push_back(&m_flats_checkbox);
}

std::vector<NoteOctave> StaffSetup::filterNotes(const std::vector<NoteOctave>& notes) const
{
   return notes
      | std::ranges::views::filter([this](NoteOctave note) {
         switch (getModifier(note.note))
         {
         case NoteModifier::FLAT:
            return m_flats_checkbox.checked();
         case NoteModifier::NATURAL:
            return true;
         case NoteModifier::SHARP:
            return m_sharps_checkbox.checked();
         }
         return false;
      })
      | std::ranges::to<std::vector>();
}

void StaffSetup::useSelectedScales()
{
   std::vector<NoteSet> note_sets;
   for (std::size_t scale_index = 0; scale_index < m_scale_buttons.size(); ++scale_index)
   {
      if (not m_scale_buttons.at(scale_index).checked())
      {
         continue;
      }
      const ScaleSpec& scale = SCALES.at(scale_index);
      for (std::size_t root_index = 0; root_index < m_root_buttons.size(); ++root_index)
      {
         if (not m_root_buttons.at(root_index).checked())
         {
            continue;
         }
         const RootSpec& root = ROOTS.at(root_index);
         const std::vector<Note> scale_notes = getNotesForKey(root.note, scale.key);
         note_sets.push_back({
            .notes=notesInOctaves(scale_notes, ALL_OCTAVES),
            .name=std::string{root.label} + " " + scale.name,
         });
      }
   }

   if (not note_sets.empty())
   {
      m_pick_notes(note_sets);
   }
}

void StaffSetup::useSelectedStrings()
{
   std::vector<NoteSet> note_sets;
   for (std::size_t i = 0; i < m_string_buttons.size(); ++i)
   {
      if (m_string_buttons.at(i).checked())
      {
         note_sets.push_back({
            .notes=filterNotes(noteOctavesForString(static_cast<int>(i))),
            .name=STRING_NAMES.at(i),
         });
      }
   }

   if (not note_sets.empty())
   {
      m_pick_notes(note_sets);
   }
}

void StaffSetup::useSelectedPositions()
{
   std::vector<NoteSet> note_sets;
   for (std::size_t i = 0; i < m_position_buttons.size(); ++i)
   {
      if (m_position_buttons.at(i).checked())
      {
         note_sets.push_back({
            .notes=filterNotes(noteOctavesForPosition(static_cast<int>(i) + 1)),
            .name=std::string{FRET_POSITION_NAMES.at(i)},
         });
      }
   }

   if (not note_sets.empty())
   {
      m_pick_notes(note_sets);
   }
}

void StaffSetup::mouseMoved(const sf::Vector2f& pos)
{
   for (Clickable* widget : m_widgets)
   {
      widget->mouseMoved(pos);
   }
}

void StaffSetup::mouseDown(const sf::Vector2f& pos)
{
   for (Clickable* widget : m_widgets)
   {
      widget->mouseDown(pos);
   }
}

void StaffSetup::mouseUp(const sf::Vector2f& pos)
{
   for (Clickable* widget : m_widgets)
   {
      widget->mouseUp(pos);
   }
}

void StaffSetup::draw(sf::RenderTarget& target, sf::RenderStates /*states*/) const
{
   for (const Clickable* widget : m_widgets)
   {
      target.draw(*widget);
   }
   target.draw(m_root_label);
   target.draw(m_scale_label);
   target.draw(m_position_label);
   target.draw(m_string_label);
}
