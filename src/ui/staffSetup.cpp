#include "staffSetup.hpp"

#include "music/chords.hpp"
#include "ui/canvas.hpp"
#include "ui/shapes.hpp"
#include "ui/theme.hpp"
#include "ui/tooltip.hpp"

#include <algorithm>
#include <format>
#include <iterator>
#include <optional>
#include <cmath>
#include <ranges>
#include <span>
#include <string_view>
#include <utility>

namespace
{

constexpr float CENTER_X = ui::CANVAS_SIZE.x / 2.f;

constexpr float TITLE_TOP = 32.f;
constexpr float SUBTITLE_TOP = 74.f;

constexpr float PANEL_LEFT = ui::CANVAS_MARGIN;
constexpr float PANEL_TOP = 178.f;
constexpr float PANEL_WIDTH = ui::CANVAS_SIZE.x - (2.f * PANEL_LEFT);
constexpr float PANEL_HEIGHT = 360.f;
constexpr float CONTENT_LEFT = PANEL_LEFT + 30.f;

constexpr float LABEL_TOP = 206.f;
constexpr float ROW_TOP = 236.f;
constexpr float SCALE_LABEL_TOP = 290.f;
constexpr float SCALE_ROW_TOP = 316.f;
constexpr float CHECKBOX_TOP = 318.f;
constexpr float CHECKBOX_CENTER_Y = CHECKBOX_TOP + 13.f;
constexpr float SHARPS_X = 280.f;
constexpr float FLATS_X = 410.f;

constexpr float CHORD_QUALITY_LABEL_TOP = 194.f;
constexpr float CHORD_QUALITY_TOP = 222.f;
constexpr float CHORD_POSITION_LABEL_TOP = 334.f;
constexpr float CHORD_POSITION_TOP = 362.f;
constexpr sf::Vector2f TOP_THREE_POSITION{CONTENT_LEFT, 424.f};

constexpr float OPTIONS_TOP = 464.f;
constexpr float SPRINT_X = CONTENT_LEFT + 200.f;
constexpr float TOOLTIP_GAP = 8.f;

constexpr float FOOTER_TOP = 564.f;
constexpr float BACK_BUTTON_WIDTH = 120.f;
constexpr float START_BUTTON_WIDTH = 200.f;
constexpr float STATUS_X = PANEL_LEFT + BACK_BUTTON_WIDTH + 20.f;

constexpr float TAB_GAP = 10.f;

struct ModeSpec
{
   std::string_view label;
   std::string_view hint; // what to pick, shown while nothing can be started
};

// Indexed by PracticeMode.
constexpr std::array<ModeSpec, PRACTICE_MODE_COUNT> MODES = {{
   {"Scales", "Pick one root and one scale."},
   {"Positions", "Pick the positions to be asked from; each covers four frets."},
   {"Strings", "Pick the strings to be asked from, low E to high e."},
   {"Chords", "Pick chord qualities and positions; every root is included."},
   {"Freeplay", "Pick a key; notes outside it will show accidentals."},
   {"Intervals", ""}, // not offered: an option of the strings
   {"Pieces", "Pick a piece, or import one from a scan or a photo."},
}};

struct SectionSpec
{
   std::string_view title;
   std::string_view subtitle;
};

// Indexed by PracticeSection.
constexpr std::array<SectionSpec, PRACTICE_SECTION_COUNT> SECTIONS = {{
   {"Drill", "Pick what you want to be asked, then start when you're ready."},
   {"Play", "Play a piece from its first note to its last, or play freely."},
}};

// As wide as fits the section with the most tabs.
constexpr float TAB_WIDTH = (PANEL_WIDTH - (3.f * TAB_GAP)) / 4.f;

// The tabs start at the left edge of the panel.
ButtonGroup::Layout tabLayout(PracticeSection section)
{
   const std::size_t count = modesIn(section).size();
   const float width = (static_cast<float>(count) * (TAB_WIDTH + TAB_GAP)) - TAB_GAP;
   return {
      .center_x = PANEL_LEFT + (width / 2.f),
      .top = 118.f,
      .button_size = {TAB_WIDTH, 44.f},
      .gap = TAB_GAP,
      .columns = count,
   };
}

constexpr ButtonGroup::Layout ROOT_LAYOUT{
   .center_x = CENTER_X,
   .top = ROW_TOP,
   .button_size = {58.f, ui::BUTTON_HEIGHT},
   .gap = ui::BUTTON_GAP,
   .columns = ROOT_NOTES.size(),
};
constexpr ButtonGroup::Layout SCALE_LAYOUT{
   .center_x = CENTER_X,
   .top = SCALE_ROW_TOP,
   .button_size = {200.f, 38.f},
   .gap = ui::BUTTON_GAP,
   .columns = 4,
};
constexpr ButtonGroup::Layout POSITION_LAYOUT{
   .center_x = CENTER_X,
   .top = ROW_TOP,
   .button_size = {82.f, ui::BUTTON_HEIGHT},
   .gap = ui::BUTTON_GAP,
   .columns = FRET_POSITION_NAMES.size(),
};
constexpr ButtonGroup::Layout STRING_LAYOUT{
   .center_x = CENTER_X,
   .top = ROW_TOP,
   .button_size = {110.f, ui::BUTTON_HEIGHT},
   .gap = ui::BUTTON_GAP,
   .columns = STRING_COUNT,
};
constexpr ButtonGroup::Layout CHORD_QUALITY_LAYOUT{
   .center_x = CENTER_X,
   .top = CHORD_QUALITY_TOP,
   .button_size = {156.f, ui::BUTTON_HEIGHT},
   .gap = ui::BUTTON_GAP,
   .columns = 5,
};
// On the strings page, below the accidentals.
constexpr float INTERVAL_LABEL_TOP = 366.f;
constexpr ButtonGroup::Layout INTERVAL_LAYOUT{
   .center_x = CENTER_X,
   .top = 394.f,
   .button_size = {92.f, ui::BUTTON_HEIGHT},
   .gap = ui::BUTTON_GAP,
   .columns = INTERVALS.size(),
};
// One piece per row: its name, the buttons to rename and delete it, and a
// scroll bar beside the rows.
constexpr std::size_t PIECE_COLUMNS = 1;
constexpr int PIECE_ROWS = 6;
constexpr float PIECE_LEFT = CONTENT_LEFT;
constexpr float PIECE_TOP = 200.f;
constexpr float PIECE_BUTTON_HEIGHT = 34.f;
constexpr float PIECE_LABEL_INSET = 16.f;
constexpr float PIECE_NAME_SIZE = 20.f;
constexpr float PIECE_GAP = 6.f;
constexpr float PIECE_ROW_STEP = PIECE_BUTTON_HEIGHT + PIECE_GAP;
// The list ends as far from the panel's edge as it begins, with the scroll
// bar or, if there is none, with the rows.
constexpr float PIECE_LIST_RIGHT = PANEL_LEFT + PANEL_WIDTH - (CONTENT_LEFT - PANEL_LEFT);
constexpr sf::FloatRect SCROLL_TRACK{
   {PIECE_LIST_RIGHT - 8.f, PIECE_TOP},
   {8.f, (static_cast<float>(PIECE_ROWS) * PIECE_ROW_STEP) - PIECE_GAP}};
constexpr float SCROLL_BAR_GAP = 12.f; // between the rows and the bar
// The buttons to rename and delete a piece are inside its row, at the right.
constexpr sf::Vector2f PIECE_ACTION_SIZE{32.f, 26.f};
constexpr float PIECE_ACTION_GAP = 4.f;
constexpr float PIECE_ACTION_INSET = (PIECE_BUTTON_HEIGHT - PIECE_ACTION_SIZE.y) / 2.f;
constexpr float PIECE_ICON_SIZE = 20.f;
// The question about deleting takes the place of both.
constexpr float DELETE_QUESTION_WIDTH = 88.f;
constexpr float SCROLL_GRAB_MARGIN = 8.f; // beside the track
constexpr float MIN_SCROLL_THUMB = 28.f;
constexpr std::size_t MAX_PIECE_LABEL_LENGTH = 60;
constexpr std::size_t MAX_PIECE_NAME_BYTES = 80;
// Not allowed in a file name on one system or another.
constexpr std::u32string_view FORBIDDEN_NAME_CHARACTERS = U"/\\:*?\"<>|";
constexpr sf::Vector2f IMPORT_BUTTON_SIZE{110.f, 34.f};
constexpr sf::Vector2f IMPORT_BUTTON_POSITION{
   PANEL_LEFT + PANEL_WIDTH - 30.f - IMPORT_BUTTON_SIZE.x, OPTIONS_TOP - 4.f};
constexpr float PIECE_RANGE_RIGHT = IMPORT_BUTTON_POSITION.x - 20.f;
constexpr ButtonGroup::Layout CHORD_POSITION_LAYOUT = [] {
   ButtonGroup::Layout layout = POSITION_LAYOUT;
   layout.top = CHORD_POSITION_TOP;
   return layout;
}();

template <typename Range, typename Projection = std::identity>
std::vector<std::string> labelsOf(const Range& items, Projection projection = {})
{
   std::vector<std::string> out;
   out.reserve(items.size());
   for (const auto& item : items)
   {
      out.emplace_back(std::invoke(projection, item));
   }
   return out;
}

ButtonGroup scaleGroup(bool advanced)
{
   std::vector<std::string> labels = labelsOf(SCALES, &ScaleSpec::label);
   if (not advanced)
   {
      labels.resize(BASIC_SCALE_COUNT);
   }
   return ButtonGroup{labels, SCALE_LAYOUT, ButtonGroup::Choice::SINGLE};
}

ButtonGroup chordQualityGroup(bool advanced)
{
   std::vector<std::string> labels = labelsOf(allChordQualities(), chordQualityButtonLabel);
   if (not advanced)
   {
      labels.resize(BASIC_CHORD_QUALITY_COUNT);
   }
   return ButtonGroup{labels, CHORD_QUALITY_LAYOUT, ButtonGroup::Choice::MULTIPLE};
}

ui::Label makeSectionLabel(std::string_view text, float top)
{
   ui::Label label{text, 16.f, &theme::Theme::text_secondary, true};
   label.placeLeft(CONTENT_LEFT, top);
   return label;
}

// The file name without its extension, shortened to fit on a button.
std::string pieceLabel(const std::string& file)
{
   std::string label = file.substr(0, file.rfind('.'));
   if (label.size() > MAX_PIECE_LABEL_LENGTH)
   {
      std::size_t length = MAX_PIECE_LABEL_LENGTH - 3;
      // Do not cut a UTF-8 character in half.
      while (length > 0 and (static_cast<unsigned char>(label.at(length)) & 0xC0) == 0x80)
      {
         --length;
      }
      label = label.substr(0, length) + "...";
   }
   return label;
}

std::vector<std::string> tabLabels(PracticeSection section)
{
   std::vector<std::string> labels;
   for (const PracticeMode mode : modesIn(section))
   {
      labels.emplace_back(MODES.at(static_cast<std::size_t>(mode)).label);
   }
   return labels;
}

// The number of rows the list can be moved down by.
int maxPieceScroll(std::size_t pieces)
{
   const int rows = static_cast<int>((pieces + PIECE_COLUMNS - 1) / PIECE_COLUMNS);
   return std::max(rows - PIECE_ROWS, 0);
}

// How wide the rows are for this many pieces: up to the scroll bar, if they
// need one.
float pieceRowWidth(std::size_t pieces)
{
   const float right = maxPieceScroll(pieces) > 0
      ? SCROLL_TRACK.position.x - SCROLL_BAR_GAP : PIECE_LIST_RIGHT;
   return right - PIECE_LEFT;
}

ButtonGroup::Layout pieceLayout(std::size_t pieces)
{
   const float width = pieceRowWidth(pieces);
   return {
      .center_x = PIECE_LEFT + (width / 2.f),
      .top = PIECE_TOP,
      .button_size = {width, PIECE_BUTTON_HEIGHT},
      .gap = PIECE_GAP,
      .columns = PIECE_COLUMNS,
   };
}

// Where the first of the two buttons inside a row begins.
float pieceActionsLeft(std::size_t pieces)
{
   return PIECE_LEFT + pieceRowWidth(pieces) - PIECE_ACTION_INSET - (2.f * PIECE_ACTION_SIZE.x)
      - PIECE_ACTION_GAP;
}

const ModeSpec& specFor(PracticeMode mode)
{
   return MODES.at(static_cast<std::size_t>(mode));
}

std::string countedSets(int count, std::string_view kind)
{
   return std::to_string(count) + " " + std::string{kind}
      + (count == 1 ? " set selected" : " sets selected");
}

std::string statusText(const PracticeSelection& selection)
{
   const int count = selectionCount(selection);
   const bool intervals = selection.mode == PracticeMode::STRINGS and hasIntervals(selection);
   if (count == 0)
   {
      if (intervals and std::ranges::contains(selection.strings, true))
      {
         return "These intervals cannot be played from these strings.";
      }
      return std::string{specFor(selection.mode).hint};
   }
   if (intervals)
   {
      return "Each note with the second note on the next string up.";
   }
   switch (selection.mode)
   {
   case PracticeMode::SCALES: return countedSets(count, "scale");
   case PracticeMode::POSITIONS: return countedSets(count, "position");
   case PracticeMode::STRINGS: return countedSets(count, "string");
   case PracticeMode::CHORDS:
      return selection.top_three_strings ? "Top 3 strings only; all roots included."
                                         : "All strings and all roots included.";
   case PracticeMode::FREEPLAY: return "Play any note to display it in this key.";
   case PracticeMode::INTERVALS: return "";
   case PracticeMode::PIECE: return "Played from start to end, one note at a time.";
   }
   std::unreachable();
}

} // namespace

StaffSetup::StaffSetup(
   const PracticeSelection& selection,
   const PracticeOptions& options,
   bool advanced,
   Callbacks callbacks)
   : m_callbacks{std::move(callbacks)}
   , m_selection{selection}
   , m_options{options}
   , m_drill_tabs{
        tabLabels(PracticeSection::DRILL),
        tabLayout(PracticeSection::DRILL),
        ButtonGroup::Choice::SINGLE}
   , m_play_tabs{
        tabLabels(PracticeSection::PLAY),
        tabLayout(PracticeSection::PLAY),
        ButtonGroup::Choice::SINGLE}
   , m_roots{labelsOf(ROOT_NOTES, noteName), ROOT_LAYOUT, ButtonGroup::Choice::SINGLE}
   , m_scales{scaleGroup(advanced)}
   , m_positions{labelsOf(FRET_POSITION_NAMES), POSITION_LAYOUT, ButtonGroup::Choice::MULTIPLE}
   , m_strings{labelsOf(STRING_NAMES), STRING_LAYOUT, ButtonGroup::Choice::MULTIPLE}
   , m_chord_qualities{chordQualityGroup(advanced)}
   , m_chord_positions{
        labelsOf(FRET_POSITION_NAMES), CHORD_POSITION_LAYOUT, ButtonGroup::Choice::MULTIPLE}
   , m_intervals{
        labelsOf(INTERVALS, &Interval::short_label),
        INTERVAL_LAYOUT,
        ButtonGroup::Choice::MULTIPLE}
   , m_pieces{{}, pieceLayout(0), ButtonGroup::Choice::SINGLE}
   , m_import_button{
        "Import", [this] { m_callbacks.import_piece(); }, IMPORT_BUTTON_SIZE}
   , m_sharps{"Sharps"}
   , m_flats{"Flats"}
   , m_top_three_strings{"Top 3 strings only"}
   , m_hint_option{"Fretboard hint"}
   , m_sprint{"60-second sprint"}
   , m_back_button{
        "Back", [this] { m_callbacks.back(); }, {BACK_BUTTON_WIDTH, ui::BUTTON_HEIGHT}}
   , m_start_button{
        "Start Practice",
        [this] { activate(); },
        {START_BUTTON_WIDTH, ui::BUTTON_HEIGHT},
        ui::ButtonStyle::PRIMARY}
   , m_title{"", 30.f, &theme::Theme::text_primary, true}
   , m_subtitle{"", 16.f, &theme::Theme::text_secondary}
   , m_root_label{makeSectionLabel("Root", LABEL_TOP)}
   , m_scale_label{makeSectionLabel("Scale", SCALE_LABEL_TOP)}
   , m_position_label{makeSectionLabel("Positions", LABEL_TOP)}
   , m_string_label{makeSectionLabel("Strings", LABEL_TOP)}
   , m_chord_quality_label{makeSectionLabel("Chord quality", CHORD_QUALITY_LABEL_TOP)}
   , m_chord_position_label{makeSectionLabel("Positions", CHORD_POSITION_LABEL_TOP)}
   , m_interval_label{makeSectionLabel("With a second note above (optional)", INTERVAL_LABEL_TOP)}
   , m_piece_range{"", 15.f, &theme::Theme::text_muted}
   , m_accidentals_label{makeSectionLabel("Include accidentals", CHECKBOX_TOP)}
   , m_status{"", 16.f, &theme::Theme::text_secondary}
{
   m_accidentals_label.placeLeftMiddle(CONTENT_LEFT, CHECKBOX_CENTER_Y);

   m_sharps.setPosition({SHARPS_X, CHECKBOX_TOP});
   m_flats.setPosition({FLATS_X, CHECKBOX_TOP});
   m_top_three_strings.setPosition(TOP_THREE_POSITION);
   m_import_button.setPosition(IMPORT_BUTTON_POSITION);
   m_hint_option.setPosition({CONTENT_LEFT, OPTIONS_TOP});
   m_hint_option.setChecked(options.fretboard_hint);
   m_sprint.setPosition({SPRINT_X, OPTIONS_TOP});
   m_sprint.setChecked(options.sprint);
   m_back_button.setPosition({PANEL_LEFT, FOOTER_TOP});
   m_start_button.setPosition({
      PANEL_LEFT + PANEL_WIDTH - START_BUTTON_WIDTH,
      FOOTER_TOP,
   });

   const auto page = [this](PracticeMode mode) -> Page& {
      return m_pages.at(static_cast<std::size_t>(mode));
   };
   Page key_page{
      .widgets = {&m_roots, &m_scales},
      .labels = {&m_root_label, &m_scale_label},
   };
   page(PracticeMode::FREEPLAY) = key_page;
   key_page.widgets.append_range(
      std::array<Interactive*, 2>{&m_hint_option, &m_sprint});
   page(PracticeMode::SCALES) = key_page;
   page(PracticeMode::POSITIONS) = {
      .widgets = {&m_positions, &m_sharps, &m_flats, &m_hint_option, &m_sprint},
      .labels = {&m_position_label, &m_accidentals_label},
   };
   page(PracticeMode::STRINGS) = {
      .widgets = {&m_strings, &m_sharps, &m_flats, &m_intervals, &m_hint_option, &m_sprint},
      .labels = {&m_string_label, &m_accidentals_label, &m_interval_label},
   };
   page(PracticeMode::CHORDS) = {
      .widgets = {&m_chord_qualities, &m_chord_positions, &m_top_three_strings,
                  &m_hint_option, &m_sprint},
      .labels = {&m_chord_quality_label, &m_chord_position_label},
   };

   page(PracticeMode::PIECE) = {
      .widgets = {&m_pieces, &m_hint_option, &m_import_button},
      .labels = {&m_piece_range},
   };

   removeUnavailableChoices(m_selection);
   if (not advanced)
   {
      removeAdvancedChoices(m_selection);
   }
   updateWidgets();
}

void StaffSetup::setAdvanced(bool advanced)
{
   m_scales = scaleGroup(advanced);
   m_chord_qualities = chordQualityGroup(advanced);
   PracticeSelection selection = m_selection;
   if (not advanced)
   {
      removeAdvancedChoices(selection);
   }
   if (selection != m_selection)
   {
      m_selection = selection;
      m_callbacks.selection_changed(m_selection);
   }
   updateWidgets();
}

void StaffSetup::setPieces(std::vector<std::string> files)
{
   m_piece_files = std::move(files);
   m_piece_message.clear();
   const auto chosen = std::ranges::find(m_piece_files, m_selection.piece);
   if (chosen == m_piece_files.end())
   {
      m_selection.piece.clear();
      m_piece_scroll = 0;
   }
   else
   {
      // Keep the chosen piece in view.
      const int row = static_cast<int>((chosen - m_piece_files.begin()) / PIECE_COLUMNS);
      m_piece_scroll = std::clamp(m_piece_scroll, row - PIECE_ROWS + 1, row);
   }
   listPieces();
}

void StaffSetup::choosePiece(const std::string& file, std::string message)
{
   if (std::ranges::contains(m_piece_files, file))
   {
      m_selection.piece = file;
      setPieces(m_piece_files); // brings it into view
      m_callbacks.selection_changed(m_selection);
   }
   showPieceMessage(std::move(message));
}

void StaffSetup::showPieceMessage(std::string message)
{
   m_piece_message = std::move(message);
   updateWidgets();
}

void StaffSetup::setImportProgress(const std::optional<std::string>& progress)
{
   if (progress != m_import_progress)
   {
      m_import_progress = progress;
      m_import_button.setEnabled(not progress.has_value());
      updateWidgets();
   }
}

void StaffSetup::scrollPieces(int rows)
{
   if (m_selection.mode != PracticeMode::PIECE)
   {
      return;
   }
   m_piece_scroll += rows;
   listPieces();
}

void StaffSetup::listPieces()
{
   m_piece_scroll = std::clamp(m_piece_scroll, 0, maxPieceScroll(m_piece_files.size()));
   // The names are drawn over the buttons, at their left.
   const std::size_t listed = std::min<std::size_t>(
      m_piece_files.size() - std::min(m_piece_files.size(), firstListedPiece()), PIECE_ROWS);
   const std::vector<std::string> labels(listed);
   m_pieces = ButtonGroup{labels, pieceLayout(m_piece_files.size()), ButtonGroup::Choice::SINGLE};

   m_piece_actions.clear();
   m_piece_icons.clear();
   for (std::size_t row = 0; row < listed; ++row)
   {
      const std::string& file = m_piece_files.at(firstListedPiece() + row);
      const float top = PIECE_TOP + (static_cast<float>(row) * PIECE_ROW_STEP) + PIECE_ACTION_INSET;
      const auto add = [&](PieceAction::Kind kind, PieceIcon icon, float left, float width) {
         const bool question = icon == PieceIcon::QUESTION;
         Button& button = m_piece_actions.emplace_back(
            question ? "Delete?" : "",
            [this, kind, file] { m_pending_action = PieceAction{.kind = kind, .file = file}; },
            sf::Vector2f{width, PIECE_ACTION_SIZE.y},
            question ? ui::ButtonStyle::DANGER
               : icon == PieceIcon::TICK ? ui::ButtonStyle::PRIMARY
               : ui::ButtonStyle::STANDARD);
         button.setPosition({left, top});
         m_piece_icons.push_back(icon);
      };
      using Kind = PieceAction::Kind;
      const float actions_left = pieceActionsLeft(m_piece_files.size());
      const float second = actions_left + PIECE_ACTION_SIZE.x + PIECE_ACTION_GAP;
      if (m_renaming == file)
      {
         add(Kind::SAVE, PieceIcon::TICK, actions_left, PIECE_ACTION_SIZE.x);
         add(Kind::CANCEL, PieceIcon::CROSS, second, PIECE_ACTION_SIZE.x);
      }
      else if (m_confirming_delete == file)
      {
         // Deleting asks once more.
         add(
            Kind::DELETE,
            PieceIcon::QUESTION,
            second + PIECE_ACTION_SIZE.x - DELETE_QUESTION_WIDTH,
            DELETE_QUESTION_WIDTH);
      }
      else
      {
         add(Kind::RENAME, PieceIcon::PENCIL, actions_left, PIECE_ACTION_SIZE.x);
         add(Kind::DELETE, PieceIcon::BIN, second, PIECE_ACTION_SIZE.x);
      }
   }

   const std::size_t first = firstListedPiece();
   m_piece_range.setString(
      maxPieceScroll(m_piece_files.size()) == 0
         ? std::string{}
         : std::format(
              "{}-{} of {}",
              first + 1,
              first + listed,
              m_piece_files.size()));
   m_piece_range.placeLeftMiddle(
      PIECE_RANGE_RIGHT - m_piece_range.width(), OPTIONS_TOP + 13.f);
   updateWidgets();
}

void StaffSetup::runPieceAction(const PieceAction& action)
{
   switch (action.kind)
   {
   case PieceAction::Kind::RENAME:
      m_confirming_delete.reset();
      m_renaming = action.file;
      m_new_name = action.file.substr(0, action.file.rfind('.'));
      listPieces();
      break;
   case PieceAction::Kind::SAVE: finishEditing(true); break;
   case PieceAction::Kind::CANCEL: finishEditing(false); break;
   case PieceAction::Kind::DELETE:
      if (m_confirming_delete == action.file)
      {
         deletePiece(action.file);
      }
      else
      {
         m_renaming.reset();
         m_confirming_delete = action.file;
         listPieces();
      }
      break;
   }
}

void StaffSetup::deletePiece(const std::string& file)
{
   m_confirming_delete.reset();
   if (const std::optional<std::string> error = m_callbacks.delete_piece(file))
   {
      m_piece_message = *error;
      listPieces();
      return;
   }
   std::erase(m_piece_files, file);
   m_piece_message = "Deleted " + pieceLabel(file) + ".";
   if (m_selection.piece == file)
   {
      m_selection.piece.clear();
      m_callbacks.selection_changed(m_selection);
   }
   listPieces();
}

void StaffSetup::textEntered(char32_t character)
{
   if (not m_renaming.has_value() or character < U' ' or character == 0x7F
       or FORBIDDEN_NAME_CHARACTERS.contains(character))
   {
      return;
   }
   const auto bytes = sf::String{character}.toUtf8();
   if (m_new_name.size() + bytes.size() <= MAX_PIECE_NAME_BYTES)
   {
      m_new_name.append(bytes.begin(), bytes.end());
   }
}

void StaffSetup::eraseCharacter()
{
   // A whole UTF-8 character.
   while (not m_new_name.empty())
   {
      const auto byte = static_cast<unsigned char>(m_new_name.back());
      m_new_name.pop_back();
      if ((byte & 0xC0) != 0x80)
      {
         break;
      }
   }
}

void StaffSetup::finishEditing(bool save)
{
   if (not m_renaming.has_value())
   {
      return;
   }
   const std::string file = *m_renaming;
   const std::size_t first = m_new_name.find_first_not_of(' ');
   const std::string name = first == std::string::npos
      ? std::string{}
      : m_new_name.substr(first, m_new_name.find_last_not_of(' ') - first + 1);
   if (save and name != file.substr(0, file.rfind('.')))
   {
      const std::expected<std::string, std::string> renamed = m_callbacks.rename_piece(file, name);
      if (not renamed.has_value())
      {
         // The name stays open, to be changed.
         m_piece_message = renamed.error();
         updateWidgets();
         return;
      }
      std::ranges::replace(m_piece_files, file, *renamed);
      std::ranges::sort(m_piece_files);
      m_piece_message = "Renamed to " + pieceLabel(*renamed) + ".";
      if (m_selection.piece == file)
      {
         m_selection.piece = *renamed;
         m_callbacks.selection_changed(m_selection);
      }
      // Keep it in view at its new place.
      const int row = static_cast<int>(std::ranges::find(m_piece_files, *renamed) - m_piece_files.begin());
      m_piece_scroll = std::clamp(m_piece_scroll, row - PIECE_ROWS + 1, row);
   }
   m_renaming.reset();
   listPieces();
}

void StaffSetup::dragScrollBar(float y)
{
   const int most = maxPieceScroll(m_piece_files.size());
   const float thumb = std::max(
      SCROLL_TRACK.size.y * static_cast<float>(PIECE_ROWS) / static_cast<float>(PIECE_ROWS + most),
      MIN_SCROLL_THUMB);
   const float share = (y - SCROLL_TRACK.position.y - (thumb / 2.f)) / (SCROLL_TRACK.size.y - thumb);
   const int row = std::clamp(static_cast<int>(std::round(share * static_cast<float>(most))), 0, most);
   if (row != m_piece_scroll)
   {
      m_piece_scroll = row;
      listPieces();
   }
}

void StaffSetup::drawPieceList(sf::RenderTarget& target, sf::RenderStates states) const
{
   const theme::Theme& theme = theme::current();
   const auto row_box = [this](std::size_t row) {
      return sf::FloatRect{
         {PIECE_LEFT, PIECE_TOP + (static_cast<float>(row) * PIECE_ROW_STEP)},
         {pieceRowWidth(m_piece_files.size()), PIECE_BUTTON_HEIGHT}};
   };
   const std::size_t listed = std::min<std::size_t>(
      m_piece_files.size() - std::min(m_piece_files.size(), firstListedPiece()), PIECE_ROWS);
   for (std::size_t row = 0; row < listed; ++row)
   {
      ui::Label name{
         pieceLabel(m_piece_files.at(firstListedPiece() + row)),
         PIECE_NAME_SIZE,
         &theme::Theme::text_primary};
      name.placeLeftMiddle(PIECE_LEFT + PIECE_LABEL_INSET, row_box(row).getCenter().y);
      // In the colour of the button below it, which is light while it is chosen.
      name.drawIn(target, states, m_pieces.textColor(row));
   }
   for (std::size_t i = 0; i < m_piece_actions.size(); ++i)
   {
      const Button& button = m_piece_actions.at(i);
      target.draw(button, states);
      const sf::FloatRect area = button.bounds();
      const sf::FloatRect box{
         area.getCenter() - sf::Vector2f{PIECE_ICON_SIZE, PIECE_ICON_SIZE} / 2.f,
         {PIECE_ICON_SIZE, PIECE_ICON_SIZE}};
      const sf::Color color = theme.text_primary;
      switch (m_piece_icons.at(i))
      {
      case PieceIcon::PENCIL: ui::drawPencil(target, box, color); break;
      case PieceIcon::BIN: ui::drawBin(target, box, color); break;
      case PieceIcon::TICK: ui::drawTick(target, box, color); break;
      case PieceIcon::CROSS: ui::drawCross(target, box, color); break;
      case PieceIcon::QUESTION: break; // it has a text
      }
   }

   if (const int most = maxPieceScroll(m_piece_files.size()); most > 0)
   {
      const float radius = SCROLL_TRACK.size.x / 2.f;
      ui::drawRoundedRect(target, SCROLL_TRACK, theme.panel_outline, sf::Color::Transparent, radius);
      const float thumb = std::max(
         SCROLL_TRACK.size.y * static_cast<float>(PIECE_ROWS) / static_cast<float>(PIECE_ROWS + most),
         MIN_SCROLL_THUMB);
      const float top = SCROLL_TRACK.position.y
         + ((SCROLL_TRACK.size.y - thumb) * static_cast<float>(m_piece_scroll) / static_cast<float>(most));
      ui::drawRoundedRect(
         target,
         {{SCROLL_TRACK.position.x, top}, {SCROLL_TRACK.size.x, thumb}},
         m_dragging_scroll_bar ? theme.text_secondary : theme.text_muted,
         sf::Color::Transparent,
         radius);
   }

   // The name that is being typed, in place of the piece's button.
   const auto renamed = m_renaming.has_value()
      ? std::ranges::find(m_piece_files, *m_renaming) : m_piece_files.end();
   const std::size_t index = static_cast<std::size_t>(renamed - m_piece_files.begin());
   if (renamed != m_piece_files.end() and index >= firstListedPiece()
       and index < firstListedPiece() + PIECE_ROWS)
   {
      // Up to the buttons that save and cancel.
      sf::FloatRect box = row_box(index - firstListedPiece());
      box.size.x = pieceActionsLeft(m_piece_files.size()) - PIECE_ACTION_GAP - PIECE_LEFT;
      ui::drawRoundedRect(target, box, theme.background, theme.glow);
      ui::Label name{m_new_name + "|", PIECE_NAME_SIZE, &theme::Theme::text_primary};
      name.placeLeftMiddle(box.position.x + PIECE_LABEL_INSET, box.getCenter().y);
      target.draw(name, states);
   }
}

std::size_t StaffSetup::firstListedPiece() const
{
   return static_cast<std::size_t>(m_piece_scroll) * PIECE_COLUMNS;
}

void StaffSetup::showSection(PracticeSection section)
{
   if (section != this->section())
   {
      changeMode(m_selection.last_modes.at(static_cast<std::size_t>(section)));
   }
}

void StaffSetup::activate()
{
   if (m_selection.mode == PracticeMode::PIECE)
   {
      if (m_selection.piece.empty())
      {
         return;
      }
      std::expected<Piece, std::string> piece = m_callbacks.load_piece(m_selection.piece);
      if (piece.has_value())
      {
         m_callbacks.start(*std::move(piece), describeExercise(m_selection));
      }
      else
      {
         m_piece_message = piece.error();
         updateWidgets();
      }
      return;
   }
   if (std::optional<Exercise> exercise = buildExercise(m_selection))
   {
      m_callbacks.start(*std::move(exercise), describeExercise(m_selection));
   }
}

void StaffSetup::selectTab(std::size_t tab)
{
   const std::span<const PracticeMode> modes = modesIn(section());
   if (tab < modes.size())
   {
      changeMode(modes[tab]);
   }
}

void StaffSetup::stepTab(int steps)
{
   const std::span<const PracticeMode> modes = modesIn(section());
   const int count = static_cast<int>(modes.size());
   const int tab = static_cast<int>(std::ranges::find(modes, m_selection.mode) - modes.begin());
   selectTab(static_cast<std::size_t>((((tab + steps) % count) + count) % count));
}

void StaffSetup::changeMode(PracticeMode mode)
{
   if (mode == m_selection.mode)
   {
      return;
   }
   setMode(m_selection, mode);
   m_piece_message.clear();
   m_renaming.reset();
   m_confirming_delete.reset();
   listPieces();
   m_callbacks.selection_changed(m_selection);
}

const ButtonGroup& StaffSetup::tabs() const
{
   return section() == PracticeSection::DRILL ? m_drill_tabs : m_play_tabs;
}

ButtonGroup& StaffSetup::tabs()
{
   return section() == PracticeSection::DRILL ? m_drill_tabs : m_play_tabs;
}

PracticeSelection StaffSetup::readWidgets() const
{
   PracticeSelection selection{
      .mode = m_selection.mode,
      .last_modes = m_selection.last_modes,
      .root = m_roots.selected(),
      .scale = m_scales.selected(),
      .positions = m_positions.flags<FRET_POSITION_NAMES.size()>(),
      .strings = m_strings.flags<STRING_COUNT>(),
      .sharps = m_sharps.checked(),
      .flats = m_flats.checked(),
      .chord_qualities =
         m_chord_qualities.flags<std::tuple_size_v<decltype(m_selection.chord_qualities)>>(),
      .chord_positions = m_chord_positions.flags<FRET_POSITION_NAMES.size()>(),
      .top_three_strings = m_top_three_strings.checked(),
      .intervals = m_intervals.flags<INTERVALS.size()>(),
      // No button is checked while the chosen piece is out of view.
      .piece = m_pieces.selected()
                  .transform([&](std::size_t i) {
                     return m_piece_files.at(firstListedPiece() + i);
                  })
                  .value_or(m_selection.piece),
   };
   setMode(selection, modesIn(section())[tabs().selected().value()]);
   return selection;
}

void StaffSetup::updateWidgets()
{
   const std::span<const PracticeMode> modes = modesIn(section());
   tabs().select(
      static_cast<std::size_t>(std::ranges::find(modes, m_selection.mode) - modes.begin()));
   const SectionSpec& spec = SECTIONS.at(static_cast<std::size_t>(section()));
   m_title.setString(spec.title);
   m_title.placeLeft(PANEL_LEFT, TITLE_TOP);
   m_subtitle.setString(spec.subtitle);
   m_subtitle.placeLeft(PANEL_LEFT, SUBTITLE_TOP);
   m_roots.select(m_selection.root);
   m_scales.select(m_selection.scale);
   m_positions.setFlags(m_selection.positions);
   m_strings.setFlags(m_selection.strings);
   m_sharps.setChecked(m_selection.sharps);
   m_flats.setChecked(m_selection.flats);
   m_chord_qualities.setFlags(m_selection.chord_qualities);
   m_chord_positions.setFlags(m_selection.chord_positions);
   m_top_three_strings.setChecked(m_selection.top_three_strings);
   m_intervals.setFlags(m_selection.intervals);
   const auto piece = std::ranges::find(m_piece_files, m_selection.piece);
   const std::size_t index = static_cast<std::size_t>(piece - m_piece_files.begin());
   const bool in_view = piece != m_piece_files.end() and index >= firstListedPiece()
      and index < firstListedPiece() + (PIECE_ROWS * PIECE_COLUMNS);
   m_pieces.select(in_view ? std::optional{index - firstListedPiece()} : std::nullopt);
   for (std::size_t i = 0; i < m_chord_qualities.size(); ++i)
   {
      m_chord_qualities.setEnabled(i, isQualityAvailable(m_selection, i));
   }
   for (std::size_t i = 0; i < m_selection.intervals.size(); ++i)
   {
      m_intervals.setEnabled(i, isIntervalAvailable(m_selection, i));
   }
   for (std::size_t i = 0; i < m_selection.strings.size(); ++i)
   {
      m_strings.setEnabled(i, isStringAvailable(m_selection, i));
   }

   m_start_button.setEnabled(selectionCount(m_selection) > 0);
   m_status.setString(pieceStatus().value_or(statusText(m_selection)));
   m_status.placeLeftMiddle(STATUS_X, FOOTER_TOP + (ui::BUTTON_HEIGHT / 2.f));
}

std::optional<std::string> StaffSetup::pieceStatus() const
{
   if (m_selection.mode != PracticeMode::PIECE)
   {
      return std::nullopt;
   }
   if (m_import_progress.has_value())
   {
      return m_import_progress;
   }
   if (not m_piece_message.empty())
   {
      return m_piece_message;
   }
   if (m_piece_files.empty())
   {
      return "Import a scan or a photo, or put MusicXML files in the pieces folder.";
   }
   return std::nullopt;
}

const StaffSetup::Page& StaffSetup::currentPage() const
{
   return m_pages.at(static_cast<std::size_t>(m_selection.mode));
}

void StaffSetup::forEachWidget(void (Interactive::*handler)(sf::Vector2f), sf::Vector2f pos)
{
   for (Interactive* widget : currentPage().widgets)
   {
      (widget->*handler)(pos);
   }
   for (Interactive* widget :
        std::initializer_list<Interactive*>{&tabs(), &m_back_button, &m_start_button})
   {
      (widget->*handler)(pos);
   }
   if (m_selection.mode == PracticeMode::PIECE)
   {
      for (Button& button : m_piece_actions)
      {
         (button.*handler)(pos);
      }
   }
}

void StaffSetup::mouseMoved(sf::Vector2f pos)
{
   forEachWidget(&Interactive::mouseMoved, pos);
   if (m_dragging_scroll_bar)
   {
      dragScrollBar(pos.y);
   }
}

void StaffSetup::mouseDown(sf::Vector2f pos)
{
   forEachWidget(&Interactive::mouseDown, pos);
   const sf::FloatRect grab{
      SCROLL_TRACK.position - sf::Vector2f{SCROLL_GRAB_MARGIN, 0.f},
      SCROLL_TRACK.size + sf::Vector2f{2.f * SCROLL_GRAB_MARGIN, 0.f}};
   if (m_selection.mode == PracticeMode::PIECE and grab.contains(pos)
       and maxPieceScroll(m_piece_files.size()) > 0)
   {
      m_dragging_scroll_bar = true;
      dragScrollBar(pos.y);
   }
}

void StaffSetup::mouseUp(sf::Vector2f pos)
{
   forEachWidget(&Interactive::mouseUp, pos);
   m_dragging_scroll_bar = false;
   // A button inside a row was clicked, not the row beneath it.
   if (m_pending_action.has_value())
   {
      updateWidgets();
   }

   PracticeSelection selection = readWidgets();
   removeUnavailableChoices(selection);
   if (selection != m_selection)
   {
      m_selection = selection;
      m_piece_message.clear();
      updateWidgets();
      m_callbacks.selection_changed(m_selection);
   }
   // The buttons beside the pieces are replaced by what they do, so that is
   // done here, after the click. Any other click takes back a question
   // about deleting.
   if (const std::optional<PieceAction> action = std::exchange(m_pending_action, std::nullopt))
   {
      runPieceAction(*action);
   }
   else if (m_confirming_delete.has_value())
   {
      m_confirming_delete.reset();
      listPieces();
   }
   if (m_selection.mode != PracticeMode::PIECE and m_renaming.has_value())
   {
      m_renaming.reset();
      listPieces();
   }
   const PracticeOptions options{
      .sprint = m_sprint.checked(),
      .fretboard_hint = m_hint_option.checked(),
   };
   if (options != m_options)
   {
      m_options = options;
      m_callbacks.options_changed(m_options);
   }
}

void StaffSetup::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
   const theme::Theme& theme = theme::current();
   ui::drawRoundedRect(
      target,
      {{PANEL_LEFT, PANEL_TOP}, {PANEL_WIDTH, PANEL_HEIGHT}},
      theme.panel_fill,
      theme.panel_outline);
   target.draw(m_title, states);
   target.draw(m_subtitle, states);
   target.draw(m_status, states);
   for (const ui::Label* label : currentPage().labels)
   {
      target.draw(*label, states);
   }

   target.draw(tabs(), states);
   target.draw(m_back_button, states);
   target.draw(m_start_button, states);
   for (const Interactive* widget : currentPage().widgets)
   {
      target.draw(*widget, states);
   }
   if (m_selection.mode == PracticeMode::PIECE)
   {
      drawPieceList(target, states);
   }
   drawOptionTooltip(target);
}

void StaffSetup::drawOptionTooltip(sf::RenderTarget& target) const
{
   struct Tooltip
   {
      const Checkbox* option;
      std::string_view text;
   };
   const std::array<Tooltip, 3> tooltips = {{
      {&m_top_three_strings, "Only chords on the G, B and high e strings. Leaves out 7th chords."},
      {&m_hint_option, "Shows where to play on the fretboard if you are stuck for 5 seconds."},
      {&m_sprint, "Answer as many as you can in a minute, without hints. Keeps your best score."},
   }};
   for (const Tooltip& tooltip : tooltips)
   {
      if (tooltip.option->hovered()
          and std::ranges::contains(currentPage().widgets, tooltip.option))
      {
         // Placed where it does not cover other controls.
         const sf::FloatRect option = tooltip.option->bounds();
         const sf::Vector2f position = tooltip.option == &m_top_three_strings
            ? sf::Vector2f{
                 option.position.x + option.size.x + TOOLTIP_GAP,
                 option.getCenter().y - (ui::TOOLTIP_HEIGHT / 2.f)}
            : sf::Vector2f{
                 option.position.x, option.position.y + option.size.y + TOOLTIP_GAP};
         ui::drawTooltip(target, position, tooltip.text);
      }
   }
}
