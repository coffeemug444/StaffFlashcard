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
constexpr float HINT_OPTION_X = 270.f;
constexpr float SPRINT_X = 470.f;
constexpr float READ_AHEAD_X = 690.f;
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
   {"Intervals", "Pick intervals and positions; every root is included."},
   {"Pieces", "Pick a piece. They are MusicXML files in the pieces folder."},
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
constexpr float TAB_WIDTH = (PANEL_WIDTH - (4.f * TAB_GAP)) / 5.f;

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
constexpr ButtonGroup::Layout INTERVAL_LAYOUT{
   .center_x = CENTER_X,
   .top = CHORD_QUALITY_TOP,
   .button_size = {130.f, ui::BUTTON_HEIGHT},
   .gap = ui::BUTTON_GAP,
   .columns = 6,
};
constexpr std::size_t PIECE_COLUMNS = 2;
constexpr int PIECE_ROWS = 6;
constexpr ButtonGroup::Layout PIECE_LAYOUT{
   .center_x = CENTER_X,
   .top = 200.f,
   .button_size = {406.f, 34.f},
   .gap = 6.f,
   .columns = PIECE_COLUMNS,
};
constexpr std::size_t MAX_PIECE_LABEL_LENGTH = 38;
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
   if (count == 0)
   {
      return std::string{specFor(selection.mode).hint};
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
   case PracticeMode::INTERVALS: return "All roots included, on neighbouring strings.";
   case PracticeMode::PIECE: return "Played from start to end, one note at a time.";
   }
   std::unreachable();
}

} // namespace

StaffSetup::StaffSetup(
   const PracticeSelection& selection,
   const PracticeOptions& options,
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
   , m_scales{labelsOf(SCALES, &ScaleSpec::label), SCALE_LAYOUT, ButtonGroup::Choice::SINGLE}
   , m_positions{labelsOf(FRET_POSITION_NAMES), POSITION_LAYOUT, ButtonGroup::Choice::MULTIPLE}
   , m_strings{labelsOf(STRING_NAMES), STRING_LAYOUT, ButtonGroup::Choice::MULTIPLE}
   , m_chord_qualities{
        labelsOf(allChordQualities(), chordQualityButtonLabel),
        CHORD_QUALITY_LAYOUT,
        ButtonGroup::Choice::MULTIPLE}
   , m_chord_positions{
        labelsOf(FRET_POSITION_NAMES), CHORD_POSITION_LAYOUT, ButtonGroup::Choice::MULTIPLE}
   , m_intervals{
        labelsOf(INTERVALS, &Interval::button_label),
        INTERVAL_LAYOUT,
        ButtonGroup::Choice::MULTIPLE}
   , m_interval_positions{
        labelsOf(FRET_POSITION_NAMES), CHORD_POSITION_LAYOUT, ButtonGroup::Choice::MULTIPLE}
   , m_pieces{{}, PIECE_LAYOUT, ButtonGroup::Choice::SINGLE}
   , m_sharps{"Sharps"}
   , m_flats{"Flats"}
   , m_top_three_strings{"Top 3 strings only"}
   , m_smart{"Smart practice"}
   , m_hint_option{"Fretboard hint"}
   , m_sprint{"60-second sprint"}
   , m_read_ahead{"Read ahead"}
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
   , m_interval_label{makeSectionLabel("Intervals", CHORD_QUALITY_LABEL_TOP)}
   , m_piece_range{"", 15.f, &theme::Theme::text_muted}
   , m_accidentals_label{makeSectionLabel("Include accidentals", CHECKBOX_TOP)}
   , m_status{"", 16.f, &theme::Theme::text_secondary}
{
   m_accidentals_label.placeLeftMiddle(CONTENT_LEFT, CHECKBOX_CENTER_Y);

   m_sharps.setPosition({SHARPS_X, CHECKBOX_TOP});
   m_flats.setPosition({FLATS_X, CHECKBOX_TOP});
   m_top_three_strings.setPosition(TOP_THREE_POSITION);
   m_smart.setPosition({CONTENT_LEFT, OPTIONS_TOP});
   m_smart.setChecked(options.smart);
   m_hint_option.setChecked(options.fretboard_hint);
   m_sprint.setPosition({SPRINT_X, OPTIONS_TOP});
   m_sprint.setChecked(options.sprint);
   m_read_ahead.setPosition({READ_AHEAD_X, OPTIONS_TOP});
   m_read_ahead.setChecked(options.read_ahead);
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
      std::array<Interactive*, 4>{&m_smart, &m_hint_option, &m_sprint, &m_read_ahead});
   page(PracticeMode::SCALES) = key_page;
   page(PracticeMode::POSITIONS) = {
      .widgets = {&m_positions, &m_sharps, &m_flats, &m_smart, &m_hint_option, &m_sprint,
                  &m_read_ahead},
      .labels = {&m_position_label, &m_accidentals_label},
   };
   page(PracticeMode::STRINGS) = {
      .widgets = {&m_strings, &m_sharps, &m_flats, &m_smart, &m_hint_option, &m_sprint,
                  &m_read_ahead},
      .labels = {&m_string_label, &m_accidentals_label},
   };
   page(PracticeMode::CHORDS) = {
      .widgets = {&m_chord_qualities, &m_chord_positions, &m_top_three_strings, &m_smart,
                  &m_hint_option, &m_sprint},
      .labels = {&m_chord_quality_label, &m_chord_position_label},
   };

   page(PracticeMode::INTERVALS) = {
      .widgets = {&m_intervals, &m_interval_positions, &m_smart, &m_hint_option, &m_sprint},
      .labels = {&m_interval_label, &m_chord_position_label},
   };
   page(PracticeMode::PIECE) = {
      .widgets = {&m_pieces, &m_hint_option},
      .labels = {&m_piece_range},
   };

   removeUnavailableQualities(m_selection);
   updateWidgets();
}

void StaffSetup::setPieces(std::vector<std::string> files)
{
   m_piece_files = std::move(files);
   m_piece_error.clear();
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
   std::vector<std::string> labels;
   for (const std::string& file :
        m_piece_files | std::views::drop(firstListedPiece())
           | std::views::take(PIECE_ROWS * PIECE_COLUMNS))
   {
      labels.push_back(pieceLabel(file));
   }
   m_pieces = ButtonGroup{labels, PIECE_LAYOUT, ButtonGroup::Choice::SINGLE};

   const std::size_t first = firstListedPiece();
   m_piece_range.setString(
      maxPieceScroll(m_piece_files.size()) == 0
         ? std::string{}
         : std::format(
              "{}-{} of {}  -  scroll for more",
              first + 1,
              first + labels.size(),
              m_piece_files.size()));
   m_piece_range.placeLeftMiddle(
      PANEL_LEFT + PANEL_WIDTH - 30.f - m_piece_range.width(), OPTIONS_TOP + 13.f);
   updateWidgets();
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
         m_piece_error = piece.error();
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
   m_piece_error.clear();
   updateWidgets();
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
      .interval_positions = m_interval_positions.flags<FRET_POSITION_NAMES.size()>(),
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
   // The only option of a piece.
   m_hint_option.setPosition(
      {m_selection.mode == PracticeMode::PIECE ? CONTENT_LEFT : HINT_OPTION_X, OPTIONS_TOP});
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
   m_interval_positions.setFlags(m_selection.interval_positions);
   const auto piece = std::ranges::find(m_piece_files, m_selection.piece);
   const std::size_t index = static_cast<std::size_t>(piece - m_piece_files.begin());
   const bool in_view = piece != m_piece_files.end() and index >= firstListedPiece()
      and index < firstListedPiece() + (PIECE_ROWS * PIECE_COLUMNS);
   m_pieces.select(in_view ? std::optional{index - firstListedPiece()} : std::nullopt);
   for (std::size_t i = 0; i < m_selection.chord_qualities.size(); ++i)
   {
      m_chord_qualities.setEnabled(i, isQualityAvailable(m_selection, i));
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
   if (not m_piece_error.empty())
   {
      return m_piece_error;
   }
   if (m_piece_files.empty())
   {
      return "Put MusicXML files for guitar in the pieces folder.";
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
}

void StaffSetup::mouseMoved(sf::Vector2f pos)
{
   forEachWidget(&Interactive::mouseMoved, pos);
}

void StaffSetup::mouseDown(sf::Vector2f pos)
{
   forEachWidget(&Interactive::mouseDown, pos);
}

void StaffSetup::mouseUp(sf::Vector2f pos)
{
   forEachWidget(&Interactive::mouseUp, pos);

   PracticeSelection selection = readWidgets();
   removeUnavailableQualities(selection);
   if (selection != m_selection)
   {
      m_selection = selection;
      m_piece_error.clear();
      updateWidgets();
      m_callbacks.selection_changed(m_selection);
   }
   const PracticeOptions options{
      .smart = m_smart.checked(),
      .sprint = m_sprint.checked(),
      .fretboard_hint = m_hint_option.checked(),
      .read_ahead = m_read_ahead.checked(),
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
   drawOptionTooltip(target);
}

void StaffSetup::drawOptionTooltip(sf::RenderTarget& target) const
{
   struct Tooltip
   {
      const Checkbox* option;
      std::string_view text;
   };
   const std::array<Tooltip, 5> tooltips = {{
      {&m_top_three_strings, "Only chords on the G, B and high e strings. Leaves out 7th chords."},
      {&m_smart, "The notes and chords you are slowest at come up more often."},
      {&m_hint_option, "Shows where to play on the fretboard if you are stuck for 5 seconds."},
      {&m_sprint, "Answer as many as you can in a minute, without hints. Keeps your best score."},
      {&m_read_ahead, "Shows the next three notes as well, so you can read ahead while you play."},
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
