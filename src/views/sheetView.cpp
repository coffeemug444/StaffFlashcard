#include "sheetView.hpp"

#include "ui/animation.hpp"
#include "ui/shapes.hpp"
#include "ui/theme.hpp"
#include "views/sheetLayout.hpp"
#include "views/staffNotation.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>

namespace
{

using namespace sheet;
using notation::BOTTOM_LINE;
using notation::TOP_LINE;

constexpr float CENTER_X = ui::CANVAS_SIZE.x / 2.f;

constexpr float TOP = 108.f;
constexpr float LINE_HEIGHT = 116.f;
constexpr std::size_t LINES_IN_VIEW = 3;
constexpr float SCROLL_SPEED = 7.f; // of the way that is left, per second
constexpr float RULE = 1.3f; // the thickness of its lines
// In the coordinates of the big staff: where a line of the sheet begins, and
// where its clef is.
constexpr float BIG_TOP = 50.f;
constexpr float CLEF_X = 150.f;
constexpr float PLAYHEAD_WIDTH = 96.f;
constexpr float PLAYHEAD_INSET = 4.f;
constexpr float PLAYHEAD_OPACITY = 0.3f;
constexpr float PLAYED_OPACITY = 0.35f;
constexpr float AHEAD_OPACITY = 0.9f;
constexpr sf::Vector2f TRACKER_SIZE{360.f, 6.f};
constexpr float TRACKER_TOP = 76.f;

constexpr float HEAD_RADIUS = 0.52f * LINE_SPACE;
constexpr sf::Vector2f HEAD_STRETCH{1.22f, 0.86f};
constexpr float HEAD_TILT = -22.f; // degrees
constexpr float OPEN_HEAD_OUTLINE = 0.18f * LINE_SPACE;
constexpr float BEAM_THICKNESS = 0.45f * LINE_SPACE;
constexpr float BEAM_STEP = 0.72f * LINE_SPACE; // from one beam to the next
constexpr float HOOK_LENGTH = 0.9f * LINE_SPACE;
constexpr sf::Vector2f FLAG_SIZE{0.8f * LINE_SPACE, 1.1f * LINE_SPACE};
constexpr float DOT_RADIUS = 0.17f * LINE_SPACE;

// The step that the player is at; past the last one when the piece is
// finished.
std::size_t currentStep(const PracticeSession& session)
{
   return static_cast<std::size_t>(session.targetNumber() - 1);
}

std::size_t lineOf(const std::vector<Line>& lines, std::size_t step)
{
   const auto line = std::ranges::find_if(lines, [&](const Line& candidate) {
      return step < candidate.first + candidate.count;
   });
   return static_cast<std::size_t>(std::min(line - lines.begin(), std::ssize(lines) - 1));
}

void fill(sf::RenderTarget& target, sf::FloatRect area, sf::Color color)
{
   sf::RectangleShape shape{area.size};
   shape.setPosition(area.position);
   shape.setFillColor(color);
   target.draw(shape);
}

// How far through the piece the player is.
void drawTracker(sf::RenderTarget& target, float progress)
{
   const theme::Theme& theme = theme::current();
   const sf::FloatRect track{{CENTER_X - (TRACKER_SIZE.x / 2.f), TRACKER_TOP}, TRACKER_SIZE};
   ui::drawRoundedRect(target, track, theme.staff, sf::Color::Transparent, TRACKER_SIZE.y / 2.f);
   if (progress > 0.f)
   {
      ui::drawRoundedRect(
         target,
         {track.position, {std::max(TRACKER_SIZE.x * progress, TRACKER_SIZE.y), TRACKER_SIZE.y}},
         theme.glow,
         sf::Color::Transparent,
         TRACKER_SIZE.y / 2.f);
   }
}

// The head, dots, stem and flags of a group, and its part of a beam.
void drawWrittenGroup(
   sf::RenderTarget& target,
   const WrittenGroup& group,
   const std::vector<WrittenGroup>& groups,
   sf::Color color,
   const StaffY& y_of)
{
   const int halvings = group.value.halvings;
   sf::CircleShape head{HEAD_RADIUS};
   head.setOrigin({HEAD_RADIUS, HEAD_RADIUS});
   head.setScale(halvings == 0 ? sf::Vector2f{1.4f, 0.9f} : HEAD_STRETCH);
   head.setRotation(sf::degrees(halvings == 0 ? 0.f : HEAD_TILT));
   const bool open = halvings <= 1;
   head.setFillColor(open ? sf::Color::Transparent : color);
   head.setOutlineColor(color);
   head.setOutlineThickness(open ? -OPEN_HEAD_OUTLINE : 0.f);
   sf::CircleShape dot{DOT_RADIUS};
   dot.setOrigin({DOT_RADIUS, DOT_RADIUS});
   dot.setFillColor(color);
   for (const int position : group.positions)
   {
      head.setPosition({group.x, y_of(position)});
      target.draw(head);
      // Dots sit in a space.
      const bool on_line = position % 2 == BOTTOM_LINE % 2;
      for (int i = 0; i < group.value.dots; ++i)
      {
         dot.setPosition(
            {group.x + HEAD_HALF_WIDTH + (LINE_SPACE * (0.45f + (0.4f * static_cast<float>(i)))),
             y_of(position + (on_line ? 1 : 0))});
         target.draw(dot);
      }
   }
   if (halvings == 0)
   {
      return;
   }

   const float direction = group.up ? 1.f : -1.f; // from the tip towards the heads
   const float stem_x = group.stemX();
   const float stem_from = group.up ? group.low_y : group.high_y;
   sf::RectangleShape stem{{STEM_WIDTH, std::abs(group.tip_y - stem_from)}};
   stem.setPosition({stem_x - (STEM_WIDTH / 2.f), std::min(group.tip_y, stem_from)});
   stem.setFillColor(color);
   target.draw(stem);

   const auto slanted = [&](sf::Vector2f from, sf::Vector2f to, float thickness) {
      sf::ConvexShape shape{4};
      shape.setPoint(0, from);
      shape.setPoint(1, to);
      shape.setPoint(2, to + sf::Vector2f{0.f, direction * thickness});
      shape.setPoint(3, from + sf::Vector2f{0.f, direction * thickness});
      shape.setFillColor(color);
      target.draw(shape);
   };
   const int strokes = halvings - EIGHTH + 1; // flags, or beams
   if (group.beam.empty())
   {
      for (int i = 0; i < strokes; ++i)
      {
         const sf::Vector2f from{stem_x, group.tip_y + (direction * BEAM_STEP * static_cast<float>(i))};
         slanted(from, from + sf::Vector2f{FLAG_SIZE.x, direction * FLAG_SIZE.y}, BEAM_THICKNESS);
      }
      return;
   }
   // Each group draws the beams to the next one of its beam, as many as both
   // have, and a hook for those that only it has.
   const auto own = std::ranges::find_if(group.beam, [&](std::size_t index) {
      return &groups.at(index) == &group;
   });
   const WrittenGroup* next = own + 1 != group.beam.end() ? &groups.at(*(own + 1)) : nullptr;
   const WrittenGroup* previous = own != group.beam.begin() ? &groups.at(*(own - 1)) : nullptr;
   const auto strokes_of = [](const WrittenGroup* other) {
      return other == nullptr ? 0 : other->value.halvings - EIGHTH + 1;
   };
   for (int i = 0; i < strokes; ++i)
   {
      const float offset = direction * BEAM_STEP * static_cast<float>(i);
      const sf::Vector2f from{stem_x, group.tip_y + offset};
      if (i < strokes_of(next))
      {
         slanted(from, {next->stemX(), next->tip_y + offset}, BEAM_THICKNESS);
      }
      else if (i >= strokes_of(previous))
      {
         const WrittenGroup* towards = next != nullptr ? next : previous;
         const float slope = (towards->tip_y - group.tip_y) / (towards->stemX() - stem_x);
         const float length = next != nullptr ? HOOK_LENGTH : -HOOK_LENGTH;
         slanted(from, from + sf::Vector2f{length, slope * length}, BEAM_THICKNESS);
      }
   }
}

// One line of the sheet where it is drawn now.
class PlacedLine
{
public:
   // The row counts the lines from the top of the sheet; it is a fraction
   // while the sheet moves. Lines fade as they move in and out of view.
   PlacedLine(const Line& line, float row)
      : m_line{line}
      , m_origin{LEFT, TOP + (row * LINE_HEIGHT)}
      , m_visibility{
           1.f - std::max({0.f, -row, row - (static_cast<float>(LINES_IN_VIEW) - 1.f)})}
   {
      // The big staff, made small: its top left corner goes to the origin.
      m_small.translate(m_origin).scale({SCALE, SCALE}).translate({0.f, -BIG_TOP});
   }

   bool isVisible() const { return m_visibility > 0.f; }
   sf::Color faded(sf::Color color, float opacity = 1.f) const
   {
      return ui::faded(color, opacity * m_visibility);
   }

   float y(int staff_position) const
   {
      return m_small.transformPoint({0.f, notation::staffY(staff_position)}).y;
   }
   float x(std::size_t step) const
   {
      return LEFT
         + (SCALE
            * (m_line.notes_left
               + ((static_cast<float>(step - m_line.first) + 0.5f) * m_line.spacing)));
   }

   // Where the player is, between the previous step and the current one
   // while the marker arrives.
   void drawPlayhead(sf::RenderTarget& target, std::size_t current, float arrival) const
   {
      float center = x(current);
      if (current > m_line.first)
      {
         center = std::lerp(x(current - 1), center, arrival);
      }
      const float width = SCALE * PLAYHEAD_WIDTH;
      ui::drawRoundedRect(
         target,
         {{center - (width / 2.f), m_origin.y + PLAYHEAD_INSET},
          {width, LINE_HEIGHT - (2.f * PLAYHEAD_INSET)}},
         ui::faded(theme::current().glow, PLAYHEAD_OPACITY * m_visibility),
         sf::Color::Transparent);
   }

   // The lines of the staff, the bar lines, the clef and the key signature.
   void drawStaff(sf::RenderTarget& target, const KeySignature& key) const
   {
      const theme::Theme& theme = theme::current();
      const sf::Color staff_color = ui::faded(theme.staff, m_visibility);
      for (int staff_line = BOTTOM_LINE; staff_line <= TOP_LINE; staff_line += 2)
      {
         fill(target, {{LEFT, y(staff_line) - (RULE / 2.f)}, {WIDTH, RULE}}, staff_color);
      }
      const float staff_top = y(TOP_LINE);
      const float staff_height = y(BOTTOM_LINE) - staff_top;
      for (const std::size_t bar : m_line.bars)
      {
         fill(
            target,
            {{x(bar) - (SCALE * m_line.spacing / 2.f), staff_top}, {RULE, staff_height}},
            staff_color);
      }
      fill(target, {{LEFT + WIDTH - RULE, staff_top}, {RULE, staff_height}}, staff_color);

      const sf::Color clef_color = ui::faded(theme.clef, m_visibility);
      notation::drawClef(target, CLEF_X, clef_color, m_small);
      notation::drawKeySignature(target, key, KEY_X, clef_color, m_small);
   }

   // The ledger lines of a step, and its accidentals. Its notes too, as
   // whole notes, if the file does not say how they are written.
   void drawStep(
      sf::RenderTarget& target,
      const Piece& piece,
      std::size_t step,
      sf::Color note_color,
      sf::Color ledger_color) const
   {
      const bool written = not piece.values.empty();
      std::vector<SpelledNote> notes;
      for (const NoteOctave& note : piece.steps.at(step))
      {
         notes.push_back(spellInKey(note, piece.key_signature));
      }
      const float center = x(step);
      const auto position = [](const SpelledNote& note) { return mapNoteToStaffIndex(note.note); };
      const auto [lowest, highest] = std::ranges::minmax(notes, {}, position);
      const float ledger = SCALE * notation::LEDGER_WIDTH * (written ? 0.8f : 1.f);
      const auto ledger_line = [&](int staff_position) {
         fill(
            target,
            {{center - (ledger / 2.f), y(staff_position) - (RULE / 2.f)}, {ledger, RULE}},
            ledger_color);
      };
      for (int line = BOTTOM_LINE - 2; line >= position(lowest); line -= 2)
      {
         ledger_line(line);
      }
      for (int line = TOP_LINE + 2; line <= position(highest); line += 2)
      {
         ledger_line(line);
      }
      sf::Transform place = m_small;
      place.translate({((center - LEFT) / SCALE) - notation::NOTE_X, 0.f});
      notation::drawNotes(target, notes, note_color, place, not written);
   }

private:
   const Line& m_line;
   sf::Vector2f m_origin;
   float m_visibility;
   sf::Transform m_small;
};

} // namespace

void SheetView::update(const PracticeSession& session, PracticeSession::TimePoint now)
{
   const auto* piece = std::get_if<Piece>(&session.exercise());
   if (piece == nullptr)
   {
      return;
   }
   const std::vector<Line> lines = breakIntoLines(*piece);
   const std::size_t current = currentStep(session);
   const std::size_t current_line = lineOf(lines, std::min(current, piece->steps.size() - 1));

   // The line that is played is the first one shown, until the last lines
   // are all in view. It moves there smoothly.
   const float wanted_top = static_cast<float>(
      std::min(current_line, lines.size() - std::min(lines.size(), LINES_IN_VIEW)));
   const float seconds = std::chrono::duration<float>(now - m_time).count();
   m_time = now;
   m_top = current == 0 or seconds < 0.f or seconds > 1.f
      ? wanted_top
      : std::lerp(m_top, wanted_top, std::min(seconds * SCROLL_SPEED, 1.f));
}

void SheetView::draw(
   sf::RenderTarget& target, const PracticeSession& session, float arrival) const
{
   const theme::Theme& theme = theme::current();
   const Piece& piece = std::get<Piece>(session.exercise());
   const std::vector<Line> lines = breakIntoLines(piece);
   const std::size_t current = currentStep(session);
   const bool finished = current >= piece.steps.size();
   const std::size_t current_line = lineOf(lines, std::min(current, piece.steps.size() - 1));

   drawTracker(
      target,
      finished ? 1.f : static_cast<float>(current) / static_cast<float>(piece.steps.size()));

   const std::vector<Answer>& answers = session.answers();
   const bool written = not piece.values.empty();
   for (std::size_t index = 0; index < lines.size(); ++index)
   {
      const Line& line = lines.at(index);
      const PlacedLine placed{line, static_cast<float>(index) - m_top};
      if (not placed.isVisible())
      {
         continue;
      }
      // The place that is played is behind everything else.
      if (not finished and index == current_line)
      {
         placed.drawPlayhead(target, current, arrival);
      }
      placed.drawStaff(target, piece.key_signature);

      const auto color_of = [&](std::size_t step, sf::Color normal) {
         // What was played is dimmed, and what was passed over is marked.
         const bool missed = step < answers.size() and answers.at(step).mistake;
         const float opacity =
            step < current ? PLAYED_OPACITY : step == current ? 1.f : AHEAD_OPACITY;
         return placed.faded(missed ? theme.text_error : normal, opacity);
      };
      const StaffY y_of = [&](int staff_position) { return placed.y(staff_position); };
      std::vector<WrittenGroup> groups;
      for (std::size_t step = line.first; step < line.first + line.count; ++step)
      {
         placed.drawStep(
            target, piece, step, color_of(step, theme.note), color_of(step, theme.ledger));
         if (written)
         {
            addWrittenGroups(groups, piece, step, placed.x(step), y_of);
         }
      }
      joinBeams(groups, line.bars);
      for (const WrittenGroup& group : groups)
      {
         drawWrittenGroup(target, group, groups, color_of(group.step, theme.note), y_of);
      }
   }
}
