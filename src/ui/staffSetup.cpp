#include "staffSetup.hpp"

#include "ui/text.hpp"
#include "ui/theme.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <iterator>
#include <ranges>
#include <sstream>
#include <string>
#include <utility>

namespace
{

constexpr const char* SAVED_SELECTION_FILE = "saved_selection.dat";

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

constexpr std::array<const char*, 5> MODE_LABELS = {
   "Scales",
   "Positions",
   "Strings",
   "Chords",
   "Freeplay",
};

constexpr float WINDOW_WIDTH = 780.f;
constexpr float WINDOW_HEIGHT = 510.f;
constexpr float TRIAD_WINDOW_HEIGHT = WINDOW_HEIGHT;
constexpr float PANEL_MARGIN = 24.f;
constexpr float PANEL_TOP = 156.f;
constexpr float PANEL_HEIGHT = 260.f;
constexpr float TRIAD_PANEL_HEIGHT = PANEL_HEIGHT;
constexpr float PANEL_PADDING_X = 24.f;

constexpr float TITLE_TOP = 20.f;
constexpr float SUBTITLE_TOP = 60.f;
constexpr float TAB_TOP = 100.f;
constexpr float TAB_HEIGHT = 42.f;
constexpr float TAB_GAP = 10.f;

constexpr float LABEL_TOP = 174.f;
constexpr float ROW1_TOP = 200.f;
constexpr float ROW2_TOP = 280.f;
constexpr float CHECKBOX_TOP = 266.f;
constexpr float HINT_TOP = 382.f;
constexpr float FOOTER_TOP = 446.f;
constexpr float TRIAD_HINT_TOP = HINT_TOP;
constexpr float TRIAD_FOOTER_TOP = FOOTER_TOP;
constexpr float TRIAD_QUALITY_LABEL_TOP = 162.f;
constexpr float TRIAD_QUALITY_TOP = 182.f;
constexpr float TRIAD_QUALITY_GAP = 6.f;
constexpr float TRIAD_POSITION_LABEL_TOP = 272.f;
constexpr float TRIAD_POSITION_TOP = 292.f;
constexpr float TRIAD_TOP_THREE_TOP = 338.f;
constexpr float TRIAD_QUALITY_BUTTON_WIDTH = 132.f;
constexpr float TRIAD_POSITION_BUTTON_WIDTH = 64.f;

constexpr float BACK_BUTTON_WIDTH = 104.f;
constexpr float START_BUTTON_WIDTH = 184.f;

constexpr float ROOT_BUTTON_WIDTH = 46.f;
constexpr float ROOT_BUTTON_GAP = 8.f;
constexpr float SCALE_BUTTON_WIDTH = 240.f;
constexpr float SCALE_BUTTON_GAP = 10.f;
constexpr float POSITION_BUTTON_WIDTH = 64.f;
constexpr float STRING_BUTTON_WIDTH = 76.f;
constexpr float SHARPS_X = 256.f;
constexpr float FLATS_X = 388.f;

constexpr float STATUS_X = PANEL_MARGIN + BACK_BUTTON_WIDTH + 16.f;
constexpr float FOOTER_CENTER_Y = FOOTER_TOP + (ui::BUTTON_HEIGHT / 2.f);

float centeredRowStart(float row_width)
{
   const float panel_width = WINDOW_WIDTH - (2.f * PANEL_MARGIN);
   return PANEL_MARGIN + ((panel_width - row_width) / 2.f);
}

} // namespace

sf::Vector2f StaffSetup::preferredSize()
{
   return {WINDOW_WIDTH, WINDOW_HEIGHT};
}

sf::Vector2f StaffSetup::currentSize() const
{
   return {
      WINDOW_WIDTH,
      m_mode == Mode::TRIADS ? TRIAD_WINDOW_HEIGHT : WINDOW_HEIGHT,
   };
}

StaffSetup::StaffSetup(
   const std::function<void(const std::vector<NoteSet>&)>& pick_notes,
   const std::function<void()>& go_back,
   const std::function<void(const sf::Vector2f&)>& set_window_size)
   : m_pick_notes{pick_notes}
   , m_go_back{go_back}
   , m_set_window_size{set_window_size}
   , m_back_button{
        "Back",
        [this] {
           if (m_go_back)
           {
              m_go_back();
           }
        },
        {BACK_BUTTON_WIDTH, ui::BUTTON_HEIGHT}}
   , m_start_button{
        "Start Practice",
        std::bind(&StaffSetup::useSelected, this),
        {START_BUTTON_WIDTH, ui::BUTTON_HEIGHT},
        ui::ButtonStyle::PRIMARY}
   , m_sharps_checkbox{"Sharps"}
   , m_flats_checkbox{"Flats"}
   , m_top_three_strings_checkbox{"Top 3 strings only"}
   , m_title{ui::makeText("Practice Setup", 30, theme::TEXT_PRIMARY, true)}
   , m_subtitle{ui::makeText(
        "Pick what you want to practise, then start when you're ready.",
        16,
        theme::TEXT_SECONDARY)}
   , m_root_label{ui::makeText("Root", 18, theme::TEXT_SECONDARY, true)}
   , m_scale_label{ui::makeText("Scale", 18, theme::TEXT_SECONDARY, true)}
   , m_position_label{ui::makeText("Positions", 18, theme::TEXT_SECONDARY, true)}
   , m_string_label{ui::makeText("Strings", 18, theme::TEXT_SECONDARY, true)}
   , m_triad_quality_label{ui::makeText("Chord quality", 18, theme::TEXT_SECONDARY, true)}
   , m_triad_position_label{ui::makeText("Positions", 18, theme::TEXT_SECONDARY, true)}
   , m_accidentals_label{ui::makeText("Include accidentals", 18, theme::TEXT_SECONDARY, true)}
   , m_hint_label{ui::makeText("", 15, theme::TEXT_MUTED)}
   , m_status_text{ui::makeText("", 16, theme::TEXT_SECONDARY)}
{
   m_panel.setPosition({PANEL_MARGIN, PANEL_TOP});
   m_panel.setSize({WINDOW_WIDTH - (2.f * PANEL_MARGIN), PANEL_HEIGHT});
   m_panel.setFillColor(theme::PANEL_FILL);
   m_panel.setOutlineColor(theme::PANEL_OUTLINE);
   m_panel.setOutlineThickness(2.f);

   ui::placeLeft(m_title, PANEL_MARGIN, TITLE_TOP);
   ui::placeLeft(m_subtitle, PANEL_MARGIN, SUBTITLE_TOP);

   // Mode tabs (radio behaviour so one practice mode is active at a time).
   const float tab_width =
      (WINDOW_WIDTH - (2.f * PANEL_MARGIN)
       - (static_cast<float>(MODE_LABELS.size() - 1) * TAB_GAP))
      / static_cast<float>(MODE_LABELS.size());
   m_mode_tabs.reserve(MODE_LABELS.size());
   for (std::size_t i = 0; i < MODE_LABELS.size(); ++i)
   {
      const Mode mode = static_cast<Mode>(i);
      m_mode_tabs.emplace_back(
         MODE_LABELS.at(i),
         sf::Vector2f{tab_width, TAB_HEIGHT},
         [this, mode] { setMode(mode); },
         true);
      m_mode_tabs.back().setPosition({
         PANEL_MARGIN + (static_cast<float>(i) * (tab_width + TAB_GAP)),
         TAB_TOP,
      });
   }

   // Scales controls.
   ui::placeLeft(m_root_label, PANEL_MARGIN + PANEL_PADDING_X, LABEL_TOP);
   const float root_row_width =
      (static_cast<float>(ROOTS.size()) * ROOT_BUTTON_WIDTH)
      + (static_cast<float>(ROOTS.size() - 1) * ROOT_BUTTON_GAP);
   const float root_start = centeredRowStart(root_row_width);
   m_root_buttons.reserve(ROOTS.size());
   for (std::size_t i = 0; i < ROOTS.size(); ++i)
   {
      m_root_buttons.emplace_back(
         ROOTS.at(i).label,
         sf::Vector2f{ROOT_BUTTON_WIDTH, ui::BUTTON_HEIGHT},
         [this, i] {
            for (std::size_t j = 0; j < m_root_buttons.size(); ++j)
            {
               m_root_buttons.at(j).setChecked(j == i);
            }
         },
         true);
      m_root_buttons.back().setPosition({
         root_start
            + (static_cast<float>(i) * (ROOT_BUTTON_WIDTH + ROOT_BUTTON_GAP)),
         ROW1_TOP,
      });
   }

   ui::placeLeft(m_scale_label, PANEL_MARGIN + PANEL_PADDING_X, LABEL_TOP + 80.f);
   const float scale_row_width =
      (2.f * SCALE_BUTTON_WIDTH) + SCALE_BUTTON_GAP;
   const float scale_start = centeredRowStart(scale_row_width);
   m_scale_buttons.reserve(SCALES.size());
   for (std::size_t i = 0; i < SCALES.size(); ++i)
   {
      m_scale_buttons.emplace_back(
         SCALES.at(i).label,
         sf::Vector2f{SCALE_BUTTON_WIDTH, ui::BUTTON_HEIGHT},
         [this, i] {
            for (std::size_t j = 0; j < m_scale_buttons.size(); ++j)
            {
               m_scale_buttons.at(j).setChecked(j == i);
            }
         },
         true);
      const std::size_t col = i % 2;
      const std::size_t row = i / 2;
      m_scale_buttons.back().setPosition({
         scale_start
            + (static_cast<float>(col) * (SCALE_BUTTON_WIDTH + SCALE_BUTTON_GAP)),
         ROW2_TOP + (static_cast<float>(row) * (ui::BUTTON_HEIGHT + SCALE_BUTTON_GAP)),
      });
   }

   // Fret positions controls.
   ui::placeLeft(m_position_label, PANEL_MARGIN + PANEL_PADDING_X, LABEL_TOP);
   const float position_row_width =
      (static_cast<float>(FRET_POSITION_NAMES.size()) * POSITION_BUTTON_WIDTH)
      + (static_cast<float>(FRET_POSITION_NAMES.size() - 1) * ui::BUTTON_GAP);
   const float position_start = centeredRowStart(position_row_width);
   m_position_buttons.reserve(FRET_POSITION_NAMES.size());
   for (std::size_t i = 0; i < FRET_POSITION_NAMES.size(); ++i)
   {
      m_position_buttons.emplace_back(
         std::string{FRET_POSITION_NAMES.at(i)},
         sf::Vector2f{POSITION_BUTTON_WIDTH, ui::BUTTON_HEIGHT});
      m_position_buttons.back().setPosition({
         position_start
            + (static_cast<float>(i) * (POSITION_BUTTON_WIDTH + ui::BUTTON_GAP)),
         ROW1_TOP,
      });
   }

   // String controls.
   ui::placeLeft(m_string_label, PANEL_MARGIN + PANEL_PADDING_X, LABEL_TOP);
   const float string_row_width =
      (static_cast<float>(STRING_NAMES.size()) * STRING_BUTTON_WIDTH)
      + (static_cast<float>(STRING_NAMES.size() - 1) * ui::BUTTON_GAP);
   const float string_start = centeredRowStart(string_row_width);
   m_string_buttons.reserve(STRING_NAMES.size());
   for (std::size_t i = 0; i < STRING_NAMES.size(); ++i)
   {
      m_string_buttons.emplace_back(
         STRING_NAMES.at(i),
         sf::Vector2f{STRING_BUTTON_WIDTH, ui::BUTTON_HEIGHT});
      m_string_buttons.back().setPosition({
         string_start
            + (static_cast<float>(i) * (STRING_BUTTON_WIDTH + ui::BUTTON_GAP)),
         ROW1_TOP,
      });
   }

   // Shared accidental filters for position and string modes.
   ui::placeLeftMiddle(
      m_accidentals_label,
      PANEL_MARGIN + PANEL_PADDING_X,
      CHECKBOX_TOP + 13.f);
   m_sharps_checkbox.setPosition({SHARPS_X, CHECKBOX_TOP});
   m_flats_checkbox.setPosition({FLATS_X, CHECKBOX_TOP});

   // Triad/chord controls. All roots and all strings are always included; the
   // quality selection is multi-select and positions remain multi-select.
   ui::placeLeft(
      m_triad_quality_label,
      PANEL_MARGIN + PANEL_PADDING_X,
      TRIAD_QUALITY_LABEL_TOP);
   const auto qualities = allChordQualities();
   constexpr std::size_t QUALITY_COLUMNS = 5;
   m_quality_buttons.reserve(qualities.size());
   for (std::size_t i = 0; i < qualities.size(); ++i)
   {
      const ChordQuality quality = qualities[i];
      const std::size_t row = i / QUALITY_COLUMNS;
      const std::size_t column = i % QUALITY_COLUMNS;
      const std::size_t row_start_index = row * QUALITY_COLUMNS;
      const std::size_t row_count =
         std::min(QUALITY_COLUMNS, qualities.size() - row_start_index);
      const float row_width =
         (static_cast<float>(row_count) * TRIAD_QUALITY_BUTTON_WIDTH)
         + (static_cast<float>(row_count - 1) * TRIAD_QUALITY_GAP);
      const float row_start = centeredRowStart(row_width);
      m_quality_buttons.emplace_back(
         chordQualityButtonLabel(quality),
         sf::Vector2f{TRIAD_QUALITY_BUTTON_WIDTH, ui::BUTTON_HEIGHT});
      m_quality_buttons.back().setPosition({
         row_start
            + (static_cast<float>(column) * (TRIAD_QUALITY_BUTTON_WIDTH + TRIAD_QUALITY_GAP)),
         TRIAD_QUALITY_TOP
            + (static_cast<float>(row) * (ui::BUTTON_HEIGHT + TRIAD_QUALITY_GAP)),
      });
   }

   ui::placeLeft(
      m_triad_position_label,
      PANEL_MARGIN + PANEL_PADDING_X,
      TRIAD_POSITION_LABEL_TOP);
   const float triad_position_row_width =
      (static_cast<float>(FRET_POSITION_NAMES.size()) * TRIAD_POSITION_BUTTON_WIDTH)
      + (static_cast<float>(FRET_POSITION_NAMES.size() - 1) * ui::BUTTON_GAP);
   const float triad_position_start = centeredRowStart(triad_position_row_width);
   m_triad_position_buttons.reserve(FRET_POSITION_NAMES.size());
   for (std::size_t i = 0; i < FRET_POSITION_NAMES.size(); ++i)
   {
      m_triad_position_buttons.emplace_back(
         std::string{FRET_POSITION_NAMES.at(i)},
         sf::Vector2f{TRIAD_POSITION_BUTTON_WIDTH, ui::BUTTON_HEIGHT});
      m_triad_position_buttons.back().setPosition({
         triad_position_start
            + (static_cast<float>(i) * (TRIAD_POSITION_BUTTON_WIDTH + ui::BUTTON_GAP)),
         TRIAD_POSITION_TOP,
      });
   }

   m_top_three_strings_checkbox.setPosition({282.f, TRIAD_TOP_THREE_TOP});

   // Footer.
   m_back_button.setPosition({PANEL_MARGIN, FOOTER_TOP});
   m_start_button.setPosition({
      WINDOW_WIDTH - PANEL_MARGIN - START_BUTTON_WIDTH,
      FOOTER_TOP,
   });

   ui::placeLeft(m_hint_label, PANEL_MARGIN + PANEL_PADDING_X, HINT_TOP);
   ui::placeLeftMiddle(m_status_text, STATUS_X, FOOTER_CENTER_Y);

   // Uniform dispatch lists for the common controls and each mode page.
   m_common_widgets.reserve(m_mode_tabs.size() + 2);
   for (ToggleButton& button : m_mode_tabs)
   {
      m_common_widgets.push_back(&button);
   }
   m_common_widgets.push_back(&m_back_button);
   m_common_widgets.push_back(&m_start_button);

   auto& scale_widgets =
      m_mode_widgets.at(static_cast<std::size_t>(Mode::SCALES));
   for (ToggleButton& button : m_root_buttons)
   {
      scale_widgets.push_back(&button);
   }
   for (ToggleButton& button : m_scale_buttons)
   {
      scale_widgets.push_back(&button);
   }

   auto& position_widgets =
      m_mode_widgets.at(static_cast<std::size_t>(Mode::POSITIONS));
   for (ToggleButton& button : m_position_buttons)
   {
      position_widgets.push_back(&button);
   }
   position_widgets.push_back(&m_sharps_checkbox);
   position_widgets.push_back(&m_flats_checkbox);

   auto& string_widgets =
      m_mode_widgets.at(static_cast<std::size_t>(Mode::STRINGS));
   for (ToggleButton& button : m_string_buttons)
   {
      string_widgets.push_back(&button);
   }
   string_widgets.push_back(&m_sharps_checkbox);
   string_widgets.push_back(&m_flats_checkbox);

   auto& triad_widgets =
      m_mode_widgets.at(static_cast<std::size_t>(Mode::TRIADS));
   for (ToggleButton& button : m_quality_buttons)
   {
      triad_widgets.push_back(&button);
   }
   for (ToggleButton& button : m_triad_position_buttons)
   {
      triad_widgets.push_back(&button);
   }
   triad_widgets.push_back(&m_top_three_strings_checkbox);

   auto& freeplay_widgets =
      m_mode_widgets.at(static_cast<std::size_t>(Mode::FREEPLAY));
   for (ToggleButton& button : m_root_buttons)
   {
      freeplay_widgets.push_back(&button);
   }
   for (ToggleButton& button : m_scale_buttons)
   {
      freeplay_widgets.push_back(&button);
   }

   loadSavedSelection();
}

void StaffSetup::loadSavedSelection()
{
   std::ifstream file(SAVED_SELECTION_FILE);
   if (not file)
   {
      setMode(Mode::SCALES);
      return;
   }

   Mode saved_mode = Mode::SCALES;
   std::vector<int> roots;
   std::vector<int> scales;
   std::vector<int> positions;
   std::vector<int> strings;
   std::vector<int> qualities;
   std::vector<int> triad_positions;
   bool sharps = false;
   bool flats = false;
   bool top_three = false;

   const auto parseIndices = [](std::istringstream& line, std::vector<int>& indices) {
      int index = 0;
      while (line >> index)
      {
         indices.push_back(index);
      }
   };

   std::string key;
   std::string line_text;
   while (std::getline(file, line_text))
   {
      std::istringstream line{line_text};
      if (not (line >> key))
      {
         continue;
      }
      if (key == "mode")
      {
         int mode = 0;
         if (line >> mode and mode >= 0
             and mode <= static_cast<int>(Mode::FREEPLAY))
         {
            saved_mode = static_cast<Mode>(mode);
         }
      }
      else if (key == "roots")
      {
         parseIndices(line, roots);
      }
      else if (key == "scales")
      {
         parseIndices(line, scales);
      }
      else if (key == "positions")
      {
         parseIndices(line, positions);
      }
      else if (key == "strings")
      {
         parseIndices(line, strings);
      }
      else if (key == "qualities")
      {
         parseIndices(line, qualities);
      }
      else if (key == "chord_positions")
      {
         parseIndices(line, triad_positions);
      }
      else if (key == "sharps")
      {
         line >> sharps;
      }
      else if (key == "flats")
      {
         line >> flats;
      }
      else if (key == "top_three")
      {
         line >> top_three;
      }
   }

   const auto applyIndices = [](const std::vector<int>& indices,
                                std::vector<ToggleButton>& buttons) {
      for (std::size_t i = 0; i < buttons.size(); ++i)
      {
         buttons.at(i).setChecked(
            std::ranges::contains(indices, static_cast<int>(i)));
      }
   };

   // Root and scale selectors are radio controls, so only restore one value.
   const auto applyRadio = [](const std::vector<int>& indices,
                              std::vector<ToggleButton>& buttons) {
      const auto it = std::ranges::find_if(indices, [&buttons](int index) {
         return index >= 0 and index < static_cast<int>(buttons.size());
      });
      if (it != indices.end())
      {
         buttons.at(static_cast<std::size_t>(*it)).setChecked(true);
      }
   };

   applyRadio(roots, m_root_buttons);
   applyRadio(scales, m_scale_buttons);
   applyIndices(positions, m_position_buttons);
   applyIndices(strings, m_string_buttons);
   applyIndices(qualities, m_quality_buttons);
   applyIndices(triad_positions, m_triad_position_buttons);
   m_sharps_checkbox.setChecked(sharps);
   m_flats_checkbox.setChecked(flats);
   m_top_three_strings_checkbox.setChecked(top_three);

   setMode(saved_mode);
}

void StaffSetup::saveSelection() const
{
   std::ofstream file(SAVED_SELECTION_FILE);
   if (not file)
   {
      return;
   }

   const auto writeIndices = [&file](const char* key,
                                     const std::vector<ToggleButton>& buttons) {
      file << key;
      for (std::size_t i = 0; i < buttons.size(); ++i)
      {
         if (buttons.at(i).checked())
         {
            file << ' ' << i;
         }
      }
      file << '\n';
   };

   file << "mode " << static_cast<int>(m_mode) << '\n';
   writeIndices("roots", m_root_buttons);
   writeIndices("scales", m_scale_buttons);
   writeIndices("positions", m_position_buttons);
   writeIndices("strings", m_string_buttons);
   writeIndices("qualities", m_quality_buttons);
   writeIndices("chord_positions", m_triad_position_buttons);
   file << "sharps " << m_sharps_checkbox.checked() << '\n';
   file << "flats " << m_flats_checkbox.checked() << '\n';
   file << "top_three " << m_top_three_strings_checkbox.checked() << '\n';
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

void StaffSetup::setMode(Mode mode)
{
   m_mode = mode;
   for (std::size_t i = 0; i < m_mode_tabs.size(); ++i)
   {
      m_mode_tabs.at(i).setChecked(i == static_cast<std::size_t>(mode));
   }

   const bool triad_mode = mode == Mode::TRIADS;
   if (m_set_window_size)
   {
      m_set_window_size({
         WINDOW_WIDTH,
         triad_mode ? TRIAD_WINDOW_HEIGHT : WINDOW_HEIGHT,
      });
   }
   m_panel.setSize({
      WINDOW_WIDTH - (2.f * PANEL_MARGIN),
      triad_mode ? TRIAD_PANEL_HEIGHT : PANEL_HEIGHT,
   });
   const float footer_top = triad_mode ? TRIAD_FOOTER_TOP : FOOTER_TOP;
   m_back_button.setPosition({PANEL_MARGIN, footer_top});
   m_start_button.setPosition({
      WINDOW_WIDTH - PANEL_MARGIN - START_BUTTON_WIDTH,
      footer_top,
   });

   switch (mode)
   {
   case Mode::SCALES:
      m_hint_label.setString("Pick one root and one scale type.");
      break;
   case Mode::POSITIONS:
      m_hint_label.setString(
         "Positions cover four frets each; accidentals are optional.");
      break;
   case Mode::STRINGS:
      m_hint_label.setString(
         "Standard tuning, low E to high e; accidentals are optional.");
      break;
   case Mode::TRIADS:
      m_hint_label.setString(
         "All roots and strings are included. Pick chord quality and positions.");
      updateTriadAvailability();
      break;
   case Mode::FREEPLAY:
      m_hint_label.setString(
         "Pick a key/scale; notes outside it will show accidentals.");
      break;
   }
   ui::placeLeft(
      m_hint_label,
      PANEL_MARGIN + PANEL_PADDING_X,
      triad_mode ? TRIAD_HINT_TOP : HINT_TOP);
   refreshSelectionState();
}

bool StaffSetup::hasSelection() const
{
   return selectionCount() > 0;
}

int StaffSetup::selectionCount() const
{
   const auto countChecked = [](const std::vector<ToggleButton>& buttons) {
      return static_cast<int>(
         std::ranges::count_if(buttons, [](const ToggleButton& button) {
            return button.checked();
         }));
   };

   switch (m_mode)
   {
   case Mode::SCALES:
      return countChecked(m_root_buttons) * countChecked(m_scale_buttons);
   case Mode::POSITIONS:
      return countChecked(m_position_buttons);
   case Mode::STRINGS:
      return countChecked(m_string_buttons);
   case Mode::TRIADS:
      return countChecked(m_quality_buttons) * countChecked(m_triad_position_buttons);
   case Mode::FREEPLAY:
      return countChecked(m_root_buttons) * countChecked(m_scale_buttons);
   }
   std::unreachable();
}

void StaffSetup::refreshSelectionState()
{
   const int count = selectionCount();
   m_start_button.setEnabled(count > 0);

   switch (m_mode)
   {
   case Mode::SCALES:
      m_status_text.setString(
         count > 0 ? std::to_string(count) + (count == 1 ? " scale set selected"
                                                         : " scale sets selected")
                   : "Pick a root and a scale to start.");
      break;
   case Mode::POSITIONS:
      m_status_text.setString(
         count > 0 ? std::to_string(count) + (count == 1 ? " position set selected"
                                                         : " position sets selected")
                   : "Pick at least one position to start.");
      break;
   case Mode::STRINGS:
      m_status_text.setString(
         count > 0 ? std::to_string(count) + (count == 1 ? " string set selected"
                                                         : " string sets selected")
                   : "Pick at least one string to start.");
      break;
   case Mode::TRIADS:
      m_status_text.setString(
         count > 0
            ? (m_top_three_strings_checkbox.checked()
                  ? "Top 3 strings only; all roots included."
                  : "All strings and all roots included.")
            : "Pick quality and position(s).");
      break;
   case Mode::FREEPLAY:
      m_status_text.setString(
         count > 0 ? "Play any note to display it in this key."
                   : "Pick a root and a scale to start.");
      break;
   }
   const float footer_center =
      ((m_mode == Mode::TRIADS) ? TRIAD_FOOTER_TOP : FOOTER_TOP)
      + (ui::BUTTON_HEIGHT / 2.f);
   ui::placeLeftMiddle(m_status_text, STATUS_X, footer_center);
}

void StaffSetup::activate()
{
   if (hasSelection())
   {
      useSelected();
   }
}

void StaffSetup::useSelected()
{
   switch (m_mode)
   {
   case Mode::SCALES:
      useSelectedScales();
      break;
   case Mode::POSITIONS:
      useSelectedPositions();
      break;
   case Mode::STRINGS:
      useSelectedStrings();
      break;
   case Mode::TRIADS:
      useSelectedTriads();
      break;
   case Mode::FREEPLAY:
      useSelectedFreeplay();
      break;
   }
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
            .chords={},
            .detail={},
            .freeplay=false,
            .key_signature=std::nullopt,
         });
      }
   }

   if (not note_sets.empty())
   {
      m_pick_notes(note_sets);
   }
}

void StaffSetup::useSelectedFreeplay()
{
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
         m_pick_notes({NoteSet{
            .notes=notesInOctaves(scale_notes, ALL_OCTAVES),
            .name=std::string{root.label} + " " + scale.name,
            .chords={},
            .detail="Freeplay",
            .freeplay=true,
            .key_signature=keySignatureForKey(root.note, scale.key),
         }});
         return;
      }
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
            .chords={},
            .detail={},
            .freeplay=false,
            .key_signature=std::nullopt,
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
            .chords={},
            .detail={},
            .freeplay=false,
            .key_signature=std::nullopt,
         });
      }
   }

   if (not note_sets.empty())
   {
      m_pick_notes(note_sets);
   }
}

void StaffSetup::updateTriadAvailability()
{
   const bool top_three_only = m_top_three_strings_checkbox.checked();
   const auto qualities = allChordQualities();
   for (std::size_t i = 0; i < m_quality_buttons.size(); ++i)
   {
      const bool is_seventh = chordToneCount(qualities[i]) > 3;
      if (top_three_only and is_seventh)
      {
         m_quality_buttons.at(i).setChecked(false);
         m_quality_buttons.at(i).setEnabled(false);
      }
      else
      {
         m_quality_buttons.at(i).setEnabled(true);
      }
   }
}

std::vector<NoteSet> StaffSetup::generateSelectedChords() const
{
   const auto qualities = allChordQualities();
   std::vector<ChordQuality> selected_qualities;
   for (std::size_t i = 0; i < m_quality_buttons.size(); ++i)
   {
      if (m_quality_buttons.at(i).checked())
      {
         selected_qualities.push_back(qualities[i]);
      }
   }

   std::vector<int> positions;
   for (std::size_t i = 0; i < m_triad_position_buttons.size(); ++i)
   {
      if (m_triad_position_buttons.at(i).checked())
      {
         positions.push_back(static_cast<int>(i) + 1);
      }
   }
   if (selected_qualities.empty() or positions.empty())
   {
      return {};
   }

   const bool top_three_only = m_top_three_strings_checkbox.checked();
   const std::vector<int> strings =
      top_three_only ? std::vector<int>{3, 4, 5} : std::vector<int>{0, 1, 2, 3, 4, 5};

   std::vector<NoteSet> result;
   for (const ChordQuality quality : selected_qualities)
   {
      if (top_three_only and chordToneCount(quality) > 3)
      {
         continue;
      }
      for (const RootSpec& root : ROOTS)
      {
         std::vector<NoteSet> sets =
            generateChordSets(root.note, quality, positions, strings);
         result.insert(
            result.end(),
            std::make_move_iterator(sets.begin()),
            std::make_move_iterator(sets.end()));
      }
   }
   return result;
}

void StaffSetup::useSelectedTriads()
{
   const std::vector<NoteSet> chord_sets = generateSelectedChords();
   if (not chord_sets.empty())
   {
      m_pick_notes(chord_sets);
   }
}

void StaffSetup::mouseMoved(const sf::Vector2f& pos)
{
   for (Clickable* widget : m_common_widgets)
   {
      widget->mouseMoved(pos);
   }
   for (Clickable* widget : m_mode_widgets.at(static_cast<std::size_t>(m_mode)))
   {
      widget->mouseMoved(pos);
   }
}

void StaffSetup::mouseDown(const sf::Vector2f& pos)
{
   for (Clickable* widget : m_common_widgets)
   {
      widget->mouseDown(pos);
   }
   for (Clickable* widget : m_mode_widgets.at(static_cast<std::size_t>(m_mode)))
   {
      widget->mouseDown(pos);
   }
}

void StaffSetup::mouseUp(const sf::Vector2f& pos)
{
   for (Clickable* widget : m_common_widgets)
   {
      widget->mouseUp(pos);
   }
   for (Clickable* widget : m_mode_widgets.at(static_cast<std::size_t>(m_mode)))
   {
      widget->mouseUp(pos);
   }
   if (m_mode == Mode::TRIADS)
   {
      updateTriadAvailability();
   }
   refreshSelectionState();
   saveSelection();
}

void StaffSetup::draw(sf::RenderTarget& target, sf::RenderStates /*states*/) const
{
   target.draw(m_panel);
   target.draw(m_title);
   target.draw(m_subtitle);
   target.draw(m_hint_label);
   target.draw(m_status_text);

   switch (m_mode)
   {
   case Mode::SCALES:
      target.draw(m_root_label);
      target.draw(m_scale_label);
      break;
   case Mode::POSITIONS:
      target.draw(m_position_label);
      target.draw(m_accidentals_label);
      break;
   case Mode::STRINGS:
      target.draw(m_string_label);
      target.draw(m_accidentals_label);
      break;
   case Mode::TRIADS:
      target.draw(m_triad_quality_label);
      target.draw(m_triad_position_label);
      break;
   case Mode::FREEPLAY:
      target.draw(m_root_label);
      target.draw(m_scale_label);
      break;
   }

   for (const Clickable* widget : m_common_widgets)
   {
      target.draw(*widget);
   }
   for (const Clickable* widget : m_mode_widgets.at(static_cast<std::size_t>(m_mode)))
   {
      target.draw(*widget);
   }
}
