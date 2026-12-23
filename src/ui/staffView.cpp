#include "staffView.hpp"

#include "bs_assert.hpp"
#include "music/glyphs.hpp"
#include "ui/animation.hpp"
#include "ui/canvas.hpp"
#include "ui/fretboardView.hpp"
#include "ui/shapes.hpp"
#include "ui/text.hpp"
#include "ui/theme.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <string>
#include <utility>

namespace
{

constexpr float CENTER_X = ui::CANVAS_SIZE.x / 2.f;
constexpr float STAFF_LEFT = 110.f;
constexpr float STAFF_WIDTH = ui::CANVAS_SIZE.x - (2.f * STAFF_LEFT);

// Vertical positions follow from the staff position of a note or line.
constexpr float LOWEST_NOTE_Y = 442.f;
constexpr float STAFF_STEP = 16.7f;
constexpr int BOTTOM_LINE = 7;
constexpr int TOP_LINE = 15;
constexpr float LINE_THICKNESS = 2.5f;
constexpr float LEDGER_WIDTH = 92.f;

// Glyph sizes, and the offsets from a glyph's text origin to its center.
constexpr float GLYPH_SIZE = 200.f;
constexpr float ACCIDENTAL_SIZE = 160.f;
constexpr sf::Vector2f NOTE_CENTER{97.5f, 222.f};
constexpr float CLEF_X = STAFF_LEFT + 170.f;
constexpr float CLEF_Y = 120.f;
constexpr sf::Vector2f ACCIDENTAL_OFFSET{30.f, 64.f}; // from the note's origin
// Accidentals are about five staff positions tall. Closer ones go side by side.
constexpr int ACCIDENTAL_CLEARANCE = 6;
constexpr float ACCIDENTAL_COLUMN_STEP = 32.f;

// Notes stay clear of the longest key signature. When reading ahead, the next
// notes follow at equal distances.
constexpr float NOTE_X = CENTER_X;
constexpr float QUEUE_STEP = 105.f;
constexpr float UPCOMING_OPACITY = 0.4f;
constexpr float SET_LABEL_Y = 62.f;
// Almost the width of a note head, so that neighbours just touch.
constexpr float ADJACENT_NOTE_OFFSET = 52.f;
constexpr float KEY_SIGNATURE_X = STAFF_LEFT + 116.f;
constexpr float KEY_SIGNATURE_SPACING = 22.f;

constexpr float TITLE_TOP = 26.f;
constexpr float DETAIL_TOP = 54.f;
constexpr float HINT_TOP = 584.f;
constexpr float SECOND_HINT_TOP = 606.f;

constexpr sf::FloatRect FRETBOARD_AREA{{170.f, 466.f}, {620.f, 112.f}};
constexpr float COUNTDOWN_TOP = 218.f;
constexpr float SPRINT_FINAL_SECONDS = 10.f;
constexpr float REVEAL_FADE_SECONDS = 0.4f;

constexpr float GHOST_ALPHA = 90.f;
constexpr sf::Vector2f GLOW_TEXTURE_SIZE{200.f, 180.f};

// A piece is shown as a sheet: lines of a staff that is this much smaller.
constexpr float SHEET_SCALE = 0.3f;
constexpr float SHEET_LEFT = 40.f;
constexpr float SHEET_WIDTH = ui::CANVAS_SIZE.x - (2.f * SHEET_LEFT);
constexpr float SHEET_TOP = 108.f;
constexpr float SHEET_LINE_HEIGHT = 116.f;
constexpr std::size_t SHEET_LINES = 3;
constexpr float SHEET_SCROLL_SPEED = 7.f; // of the way that is left, per second
constexpr float SHEET_RULE = 1.3f; // the thickness of its lines
// In the coordinates of the big staff: where a line of the sheet begins, and
// where its clef, key signature and first note are.
constexpr float SHEET_BIG_TOP = 50.f;
constexpr float SHEET_CLEF_X = 150.f;
constexpr float SHEET_KEY_X = 110.f;
constexpr float SHEET_NOTES_GAP = 90.f; // after the key signature
constexpr float SHEET_STEP = 100.f;
constexpr float SHEET_WIDEST_STEP = 190.f;
constexpr float PLAYHEAD_WIDTH = 96.f;
constexpr float PLAYHEAD_INSET = 4.f;
constexpr float PLAYHEAD_OPACITY = 0.3f;
constexpr float PLAYED_OPACITY = 0.35f;
constexpr float AHEAD_OPACITY = 0.9f;
constexpr sf::Vector2f TRACKER_SIZE{360.f, 6.f};
constexpr float TRACKER_TOP = 76.f;

// Notes as they are written, drawn at the size of the sheet. All lengths are
// in line spaces of its staff.
constexpr float LINE_SPACE = 2.f * STAFF_STEP * SHEET_SCALE;
constexpr float HEAD_RADIUS = 0.52f * LINE_SPACE;
constexpr sf::Vector2f HEAD_STRETCH{1.22f, 0.86f};
constexpr float HEAD_TILT = -22.f; // degrees
constexpr float HEAD_HALF_WIDTH = 0.6f * LINE_SPACE;
constexpr float OPEN_HEAD_OUTLINE = 0.18f * LINE_SPACE;
constexpr float STEM_LENGTH = 3.3f * LINE_SPACE;
constexpr float SHORTEST_STEM = 2.4f * LINE_SPACE;
constexpr float STEM_WIDTH = 1.3f;
constexpr float BEAM_THICKNESS = 0.45f * LINE_SPACE;
constexpr float BEAM_STEP = 0.72f * LINE_SPACE; // from one beam to the next
constexpr float STEEPEST_BEAM = 1.2f * LINE_SPACE; // from end to end
constexpr float HOOK_LENGTH = 0.9f * LINE_SPACE;
constexpr sf::Vector2f FLAG_SIZE{0.8f * LINE_SPACE, 1.1f * LINE_SPACE};
constexpr float DOT_RADIUS = 0.17f * LINE_SPACE;
constexpr int MIDDLE_LINE = (BOTTOM_LINE + TOP_LINE) / 2;
constexpr int EIGHTH = 3; // halvings

// The notes of a step that share a stem: one voice and one value.
struct WrittenGroup
{
   std::size_t step;
   float x;
   std::vector<int> positions; // on the staff, lowest first
   float low_y; // of the lowest and the highest head
   float high_y;
   NoteValue value;
   bool up; // the stem
   float tip_y; // where the stem ends
   // The groups it shares a beam with, itself included, in order; empty if
   // it has flags of its own.
   std::vector<std::size_t> beam;

   float stemX() const { return x + ((up ? 1.f : -1.f) * (HEAD_HALF_WIDTH - (STEM_WIDTH / 2.f))); }
};

template <typename YOf>
void addWrittenGroups(
   std::vector<WrittenGroup>& groups,
   const Piece& piece,
   std::size_t step,
   float x,
   const YOf& y_of)
{
   const std::vector<NoteOctave>& notes = piece.steps.at(step);
   const std::vector<NoteValue>& values = piece.values.at(step);
   const std::size_t first = groups.size();
   for (std::size_t i = 0; i < notes.size(); ++i)
   {
      const NoteValue& value = values.at(i);
      const int position = mapNoteToStaffIndex(notes.at(i));
      const auto same = std::ranges::find_if(
         groups.begin() + static_cast<std::ptrdiff_t>(first), groups.end(), [&](const WrittenGroup& group) {
            return group.value.voice == value.voice and group.value.halvings == value.halvings;
         });
      if (same != groups.end())
      {
         same->positions.push_back(position);
         same->high_y = y_of(position);
         continue;
      }
      groups.push_back({
         .step = step,
         .x = x,
         .positions = {position},
         .low_y = y_of(position),
         .high_y = y_of(position),
         .value = value,
         .up = true,
         .tip_y = 0.f,
         .beam = {},
      });
   }
   // Stems as the file says. Otherwise two voices point apart, and one
   // points away from the edge of the staff.
   const std::size_t count = groups.size() - first;
   for (std::size_t i = first; i < groups.size(); ++i)
   {
      WrittenGroup& group = groups.at(i);
      const float middle = static_cast<float>(group.positions.front() + group.positions.back()) / 2.f;
      group.up = group.value.stem_up.value_or(
         count > 1 ? i + 1 == groups.size() : middle < static_cast<float>(MIDDLE_LINE));
      group.tip_y = group.up ? group.high_y - STEM_LENGTH : group.low_y + STEM_LENGTH;
   }
}

// Finds the groups that are beamed together, and ends their stems on the
// beam. A beam that does not begin and end within the line is left out: its
// notes keep their flags. Neither does a beam cross a bar line: scanned
// scores have beams that never end.
void joinBeams(std::vector<WrittenGroup>& groups, std::span<const std::size_t> bars)
{
   std::vector<std::pair<int, std::vector<std::size_t>>> open; // by voice
   for (std::size_t i = 0; i < groups.size(); ++i)
   {
      if (std::ranges::contains(bars, groups.at(i).step)
          and (i == 0 or groups.at(i - 1).step != groups.at(i).step))
      {
         open.clear();
      }
      const NoteValue& value = groups.at(i).value;
      auto run = std::ranges::find(open, value.voice, &std::pair<int, std::vector<std::size_t>>::first);
      if (value.halvings < EIGHTH or value.beam == NoteValue::Beam::NONE)
      {
         continue;
      }
      if (value.beam == NoteValue::Beam::BEGIN)
      {
         if (run != open.end())
         {
            open.erase(run);
         }
         open.push_back({value.voice, {i}});
         continue;
      }
      if (run == open.end())
      {
         continue;
      }
      run->second.push_back(i);
      if (value.beam != NoteValue::Beam::END)
      {
         continue;
      }
      const std::vector<std::size_t> beam = std::move(run->second);
      open.erase(run);

      // One direction for all, and a straight line from the first stem to
      // the last that is not steep and leaves every stem long enough.
      const bool up = groups.at(beam.front()).up;
      const auto natural = [&](std::size_t index) {
         const WrittenGroup& group = groups.at(index);
         return up ? group.high_y - STEM_LENGTH : group.low_y + STEM_LENGTH;
      };
      for (const std::size_t index : beam)
      {
         groups.at(index).up = up;
      }
      const float left = groups.at(beam.front()).stemX();
      const float width = std::max(groups.at(beam.back()).stemX() - left, 1.f);
      float start = natural(beam.front());
      const float rise =
         std::clamp(natural(beam.back()) - start, -STEEPEST_BEAM, STEEPEST_BEAM);
      const auto beam_y = [&](std::size_t index) {
         return start + (rise * (groups.at(index).stemX() - left) / width);
      };
      float shift = 0.f;
      for (const std::size_t index : beam)
      {
         const WrittenGroup& group = groups.at(index);
         const float limit = up ? group.high_y - SHORTEST_STEM : group.low_y + SHORTEST_STEM;
         shift = up ? std::min(shift, limit - beam_y(index)) : std::max(shift, limit - beam_y(index));
      }
      start += shift;
      for (const std::size_t index : beam)
      {
         groups.at(index).tip_y = beam_y(index);
         groups.at(index).beam = beam;
      }
   }
}

template <typename YOf>
void drawWrittenGroup(
   sf::RenderTarget& target,
   const WrittenGroup& group,
   const std::vector<WrittenGroup>& groups,
   sf::Color color,
   const YOf& y_of)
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

// One line of the sheet.
struct SheetLine
{
   std::size_t first; // step
   std::size_t count;
   std::vector<std::size_t> bars; // the steps that begin a bar within the line
   float notes_left; // where the notes begin, in the big staff
   float spacing; // from one step to the next
};

// Breaks the piece into lines, between bars where it can.
std::vector<SheetLine> sheetLines(const Piece& piece)
{
   const float notes_left = SHEET_KEY_X + 50.f
      + (static_cast<float>(piece.key_signature.positions.size()) * KEY_SIGNATURE_SPACING)
      + SHEET_NOTES_GAP;
   const float room = (SHEET_WIDTH / SHEET_SCALE) - notes_left;
   const std::size_t most = static_cast<std::size_t>(room / SHEET_STEP);

   std::vector<SheetLine> lines;
   const auto add = [&](std::size_t first, std::size_t count, bool new_bar) {
      const bool fits = not lines.empty() and lines.back().count + count <= most;
      if (not fits)
      {
         lines.push_back({.first = first, .count = 0, .bars = {}, .notes_left = notes_left, .spacing = 0.f});
      }
      else if (new_bar)
      {
         lines.back().bars.push_back(first);
      }
      lines.back().count += count;
   };
   std::vector<std::size_t> bars = piece.bar_starts;
   if (bars.empty() or bars.front() != 0)
   {
      bars.insert(bars.begin(), 0);
   }
   for (std::size_t bar = 0; bar < bars.size(); ++bar)
   {
      const std::size_t end = bar + 1 < bars.size() ? bars.at(bar + 1) : piece.steps.size();
      // A bar that is too long for one line goes over several.
      for (std::size_t first = bars.at(bar); first < end; first += most)
      {
         add(first, std::min(most, end - first), first == bars.at(bar));
      }
   }
   for (SheetLine& line : lines)
   {
      line.spacing = std::min(room / static_cast<float>(line.count), SHEET_WIDEST_STEP);
   }
   return lines;
}

const sf::String NOTE_GLYPH = sf::String{' '} + sf::String{glyphs::WHOLE_NOTE};

sf::Color withAlpha(sf::Color color, float alpha)
{
   color.a = static_cast<std::uint8_t>(alpha);
   return color;
}

sf::Text makeGlyph(const sf::String& glyph, float size, sf::Color color)
{
   sf::Text text = ui::makeText(glyph, size);
   text.setFillColor(color);
   return text;
}

float staffY(int staff_position)
{
   return LOWEST_NOTE_Y - (static_cast<float>(staff_position) * STAFF_STEP);
}

void drawLine(
   sf::RenderTarget& target,
   int staff_position,
   float left,
   float width,
   sf::Color color,
   const sf::RenderStates& states = {})
{
   sf::RectangleShape line{{width, LINE_THICKNESS}};
   line.setPosition({left, staffY(staff_position) - (LINE_THICKNESS / 2.f)});
   line.setFillColor(color);
   target.draw(line, states);
}

char32_t accidentalGlyph(NoteModifier modifier)
{
   switch (modifier)
   {
   case NoteModifier::FLAT: return glyphs::FLAT;
   case NoteModifier::NATURAL: return glyphs::NATURAL;
   case NoteModifier::SHARP: return glyphs::SHARP;
   }
   std::unreachable();
}

std::string_view hintFor(const Exercise& exercise)
{
   if (std::holds_alternative<Freeplay>(exercise))
   {
      return "Play any note to see it on the staff";
   }
   if (std::holds_alternative<Piece>(exercise))
   {
      return "Play the piece at your own pace; the notes follow you";
   }
   if (const auto* chords = std::get_if<ChordPractice>(&exercise))
   {
      return chords->unit == "chord" ? "Play the chord shown on the staff"
                                     : "Play both notes shown on the staff together";
   }
   return "Play the note shown on the staff";
}

// The key signature the exercise is written in, if any.
const KeySignature* keySignatureOf(const Exercise& exercise)
{
   if (const auto* freeplay = std::get_if<Freeplay>(&exercise))
   {
      return &freeplay->key_signature;
   }
   if (const auto* piece = std::get_if<Piece>(&exercise))
   {
      return &piece->key_signature;
   }
   if (const auto* notes = std::get_if<NotePractice>(&exercise);
       notes != nullptr and notes->key_signature.has_value())
   {
      return &*notes->key_signature;
   }
   return nullptr;
}

// How far the queue still has to move after a note was answered.
float queueSlide(float arrival)
{
   return QUEUE_STEP * (1.f - arrival);
}

// The center of the note head.
sf::Vector2f notePosition(NoteOctave note, float x_offset)
{
   return {NOTE_X + x_offset, staffY(mapNoteToStaffIndex(note))};
}

// Shifts every other note of adjacent staff positions (seconds) sideways so
// that whole-note heads do not overlap.
std::vector<float> noteOffsets(std::span<const NoteOctave> notes)
{
   std::vector<std::size_t> order(notes.size());
   for (std::size_t i = 0; i < order.size(); ++i)
   {
      order.at(i) = i;
   }
   const auto position = [&](std::size_t i) { return mapNoteToStaffIndex(notes[i]); };
   std::ranges::sort(order, {}, position);

   std::vector<float> offsets(notes.size(), 0.f);
   for (std::size_t i = 1; i < order.size(); ++i)
   {
      const std::size_t previous = order.at(i - 1);
      const std::size_t current = order.at(i);
      if (position(current) - position(previous) <= 1 and offsets.at(previous) == 0.f)
      {
         offsets.at(current) = ADJACENT_NOTE_OFFSET;
      }
   }
   return offsets;
}

// Gives each accidental a column, counted leftwards from the one next to the
// notes, so that accidentals of notes that are close together do not overlap.
// As in printed music, the highest note gets the nearest column.
std::vector<int> accidentalColumns(std::span<const SpelledNote> notes)
{
   const auto position = [&](std::size_t i) { return mapNoteToStaffIndex(notes[i].note); };
   std::vector<std::size_t> order;
   for (std::size_t i = 0; i < notes.size(); ++i)
   {
      if (notes[i].accidental.has_value())
      {
         order.push_back(i);
      }
   }
   std::ranges::sort(order, std::ranges::greater{}, position);

   std::vector<int> columns(notes.size(), 0);
   std::vector<std::size_t> placed;
   for (const std::size_t note : order)
   {
      const auto collides = [&](std::size_t other) {
         return columns.at(other) == columns.at(note)
            and std::abs(position(other) - position(note)) < ACCIDENTAL_CLEARANCE;
      };
      while (std::ranges::any_of(placed, collides))
      {
         ++columns.at(note);
      }
      placed.push_back(note);
   }
   return columns;
}

// Blurs a row-major image along one axis. Pixels outside it are empty.
std::vector<float> blur(
   const std::vector<float>& pixels,
   sf::Vector2i size,
   sf::Vector2i direction,
   float sigma)
{
   const int radius = static_cast<int>(std::ceil(3.f * sigma));
   std::vector<float> kernel;
   float total = 0.f;
   for (int i = -radius; i <= radius; ++i)
   {
      const float distance = static_cast<float>(i) / sigma;
      kernel.push_back(std::exp(-0.5f * distance * distance));
      total += kernel.back();
   }

   std::vector<float> out(pixels.size(), 0.f);
   for (int y = 0; y < size.y; ++y)
   {
      for (int x = 0; x < size.x; ++x)
      {
         float sum = 0.f;
         for (int i = -radius; i <= radius; ++i)
         {
            const sf::Vector2i source = sf::Vector2i{x, y} + (direction * i);
            if (source.x >= 0 and source.x < size.x and source.y >= 0 and source.y < size.y)
            {
               sum += kernel.at(i + radius) * pixels.at((source.y * size.x) + source.x);
            }
         }
         out.at((y * size.x) + x) = sum / total;
      }
   }
   return out;
}

// A white note head blurred at several widths: bright next to the note, with
// a wide, smooth falloff.
sf::Texture makeGlowTexture()
{
   struct Layer
   {
      float sigma;
      float strength;
   };
   constexpr std::array<Layer, 3> LAYERS = {{{4.f, 0.45f}, {10.f, 0.5f}, {20.f, 0.6f}}};

   const sf::Vector2u size{GLOW_TEXTURE_SIZE};
   sf::RenderTexture canvas{size};
   canvas.clear(sf::Color::Transparent);
   sf::Text head = makeGlyph(NOTE_GLYPH, GLYPH_SIZE, sf::Color::White);
   head.setPosition((GLOW_TEXTURE_SIZE / 2.f) - NOTE_CENTER);
   canvas.draw(head);
   canvas.display();
   const sf::Image note = canvas.getTexture().copyToImage();

   std::vector<float> shape;
   for (unsigned y = 0; y < size.y; ++y)
   {
      for (unsigned x = 0; x < size.x; ++x)
      {
         shape.push_back(static_cast<float>(note.getPixel({x, y}).a) / 255.f);
      }
   }

   std::vector<float> glow(shape.size(), 0.f);
   const sf::Vector2i signed_size{size};
   for (const Layer& layer : LAYERS)
   {
      const std::vector<float> blurred = blur(
         blur(shape, signed_size, {1, 0}, layer.sigma), signed_size, {0, 1}, layer.sigma);
      for (std::size_t i = 0; i < glow.size(); ++i)
      {
         glow.at(i) += layer.strength * blurred.at(i);
      }
   }

   sf::Image image{size, sf::Color::White};
   for (unsigned y = 0; y < size.y; ++y)
   {
      for (unsigned x = 0; x < size.x; ++x)
      {
         const float alpha = std::min(glow.at((y * size.x) + x), 1.f);
         image.setPixel({x, y}, withAlpha(sf::Color::White, std::round(255.f * alpha)));
      }
   }
   sf::Texture texture{image};
   texture.setSmooth(true);
   return texture;
}

} // namespace

StaffView::StaffView()
   : m_glow_texture{makeGlowTexture()}
{
}

void StaffView::draw(
   sf::RenderTarget& target,
   const PracticeSession& session,
   const Style& style,
   PracticeSession::TimePoint now) const
{
   drawTexts(target, session);
   if (session.follows())
   {
      drawSheet(target, session, style.arrival, now);
      drawReveal(target, session, now);
      return;
   }
   drawStaff(target, session.exercise());
   drawReveal(target, session, now);
   drawSprint(target, session, now);
   if (session.notes().empty() or session.phase(now) == PracticeSession::Phase::COUNTDOWN)
   {
      return;
   }

   // In a queue the current note slides into place and brightens.
   Style current = style;
   if (session.readsAhead())
   {
      current.transform = sf::Transform{}.translate({queueSlide(style.arrival), 0.f});
      current.opacity = std::lerp(UPCOMING_OPACITY, 1.f, style.arrival);
      drawUpcoming(target, session, style.arrival);
   }
   drawCurrent(target, session, current, now);
}

void StaffView::drawCurrent(
   sf::RenderTarget& target,
   const PracticeSession& session,
   const Style& style,
   PracticeSession::TimePoint now) const
{
   const theme::Theme& theme = theme::current();
   const sf::RenderStates states{style.transform};
   drawLedgerLines(
      target, session.notes(), ui::faded(theme.ledger, style.opacity), states);

   const float intensity = session.feedbackIntensity(now);
   if (intensity > 0.f)
   {
      if (session.feedback() == PracticeSession::Feedback::CORRECT)
      {
         std::vector<NoteOctave> notes;
         std::ranges::transform(
            session.notes(), std::back_inserter(notes), &SpelledNote::note);
         drawGlow(target, notes, style, intensity);
      }
      else
      {
         drawGlow(target, session.matchedNotes(), style, intensity);
         drawGhosts(target, session.ghostNotes(), intensity);
      }
   }
   drawNotes(target, session.notes(), ui::faded(theme.note, style.opacity), states);
}

void StaffView::drawUpcoming(
   sf::RenderTarget& target,
   const PracticeSession& session,
   float arrival)
{
   const theme::Theme& theme = theme::current();
   const std::deque<PracticeSession::Target>& queue = session.queue();
   const bool several_sets = std::ranges::any_of(queue, [&](const auto& upcoming) {
      return upcoming.title != queue.front().title;
   });
   for (std::size_t i = 1; i < queue.size(); ++i)
   {
      // The last one may have just joined the queue.
      const bool joined = i + 1 == queue.size() and session.queueGrew();
      const float opacity = UPCOMING_OPACITY * (joined ? arrival : 1.f);
      const float x = (static_cast<float>(i) * QUEUE_STEP) + queueSlide(arrival);
      const sf::RenderStates states{sf::Transform{}.translate({x, 0.f})};
      drawLedgerLines(target, queue[i].notes, ui::faded(theme.ledger, opacity), states);
      drawNotes(target, queue[i].notes, ui::faded(theme.note, opacity), states);
      if (several_sets)
      {
         sf::Text label = ui::makeText(queue[i].title, 15.f, true);
         label.setFillColor(ui::faded(theme.text_title, opacity / UPCOMING_OPACITY * 0.7f));
         const sf::FloatRect bounds = label.getGlobalBounds();
         label.move(sf::Vector2f{NOTE_X + x, SET_LABEL_Y} - bounds.getCenter());
         target.draw(label);
      }
   }
}

void StaffView::drawSheet(
   sf::RenderTarget& target,
   const PracticeSession& session,
   float arrival,
   PracticeSession::TimePoint now) const
{
   const theme::Theme& theme = theme::current();
   const Piece& piece = std::get<Piece>(session.exercise());
   const std::vector<SheetLine> lines = sheetLines(piece);
   const std::size_t current = static_cast<std::size_t>(session.targetNumber() - 1);
   const auto line_of = [&](std::size_t step) {
      const auto line = std::ranges::find_if(lines, [&](const SheetLine& candidate) {
         return step < candidate.first + candidate.count;
      });
      return static_cast<std::size_t>(std::min(line - lines.begin(), std::ssize(lines) - 1));
   };
   const bool finished = current >= piece.steps.size();
   const std::size_t current_line = line_of(std::min(current, piece.steps.size() - 1));

   // The line that is played is the first one shown, until the last lines
   // are all in view. It moves there smoothly.
   const float wanted_top = static_cast<float>(
      std::min(current_line, lines.size() - std::min(lines.size(), SHEET_LINES)));
   const float seconds = std::chrono::duration<float>(now - m_sheet_time).count();
   m_sheet_time = now;
   m_sheet_top = current == 0 or seconds < 0.f or seconds > 1.f
      ? wanted_top
      : std::lerp(m_sheet_top, wanted_top, std::min(seconds * SHEET_SCROLL_SPEED, 1.f));

   // How far through the piece the player is.
   const float progress = finished
      ? 1.f : static_cast<float>(current) / static_cast<float>(piece.steps.size());
   const sf::FloatRect track{
      {CENTER_X - (TRACKER_SIZE.x / 2.f), TRACKER_TOP}, TRACKER_SIZE};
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

   const std::vector<Answer>& answers = session.answers();
   const float sheet_lines = static_cast<float>(SHEET_LINES);
   for (std::size_t index = 0; index < lines.size(); ++index)
   {
      // Lines fade as they move in and out of view.
      const float row = static_cast<float>(index) - m_sheet_top;
      const float visibility = 1.f - std::max({0.f, -row, row - (sheet_lines - 1.f)});
      if (visibility <= 0.f)
      {
         continue;
      }
      const SheetLine& line = lines.at(index);
      const sf::Vector2f origin{SHEET_LEFT, SHEET_TOP + (row * SHEET_LINE_HEIGHT)};
      // The big staff, made small: its top left corner goes to the origin.
      sf::Transform small;
      small.translate(origin).scale({SHEET_SCALE, SHEET_SCALE}).translate({0.f, -SHEET_BIG_TOP});
      const auto y_of = [&](int staff_position) {
         return small.transformPoint({0.f, staffY(staff_position)}).y;
      };
      const auto x_of = [&](std::size_t step) {
         return SHEET_LEFT
            + (SHEET_SCALE * (line.notes_left + ((static_cast<float>(step - line.first) + 0.5f) * line.spacing)));
      };
      const auto rule = [&](sf::FloatRect area, sf::Color color) {
         sf::RectangleShape shape{area.size};
         shape.setPosition(area.position);
         shape.setFillColor(color);
         target.draw(shape);
      };

      // The place that is played, behind everything else.
      if (not finished and index == current_line)
      {
         float x = x_of(current);
         if (current > line.first)
         {
            x = std::lerp(x_of(current - 1), x, arrival);
         }
         const float width = SHEET_SCALE * PLAYHEAD_WIDTH;
         ui::drawRoundedRect(
            target,
            {{x - (width / 2.f), origin.y + PLAYHEAD_INSET},
             {width, SHEET_LINE_HEIGHT - (2.f * PLAYHEAD_INSET)}},
            ui::faded(theme.glow, PLAYHEAD_OPACITY * visibility),
            sf::Color::Transparent);
      }

      const sf::Color staff_color = ui::faded(theme.staff, visibility);
      for (int staff_line = BOTTOM_LINE; staff_line <= TOP_LINE; staff_line += 2)
      {
         rule(
            {{SHEET_LEFT, y_of(staff_line) - (SHEET_RULE / 2.f)}, {SHEET_WIDTH, SHEET_RULE}},
            staff_color);
      }
      const float staff_top = y_of(TOP_LINE);
      const float staff_height = y_of(BOTTOM_LINE) - staff_top;
      for (const std::size_t bar : line.bars)
      {
         rule(
            {{x_of(bar) - (SHEET_SCALE * line.spacing / 2.f), staff_top}, {SHEET_RULE, staff_height}},
            staff_color);
      }
      rule({{SHEET_LEFT + SHEET_WIDTH - SHEET_RULE, staff_top}, {SHEET_RULE, staff_height}}, staff_color);

      const sf::Color clef_color = ui::faded(theme.clef, visibility);
      sf::Text clef = makeGlyph(glyphs::CLEF, GLYPH_SIZE, clef_color);
      clef.setPosition({SHEET_CLEF_X, CLEF_Y});
      target.draw(clef, small);
      sf::Text sign =
         makeGlyph(accidentalGlyph(piece.key_signature.accidental), ACCIDENTAL_SIZE, clef_color);
      float sign_x = SHEET_KEY_X;
      for (const NoteOctave& position : piece.key_signature.positions)
      {
         sign.setPosition(
            {sign_x, staffY(mapNoteToStaffIndex(position)) - NOTE_CENTER.y + ACCIDENTAL_OFFSET.y});
         target.draw(sign, small);
         sign_x += KEY_SIGNATURE_SPACING;
      }

      const auto color_of = [&](std::size_t step, sf::Color normal) {
         // What was played is dimmed, and what was passed over is marked.
         const bool missed = step < answers.size() and answers.at(step).mistake;
         const float opacity = step < current ? PLAYED_OPACITY : step == current ? 1.f : AHEAD_OPACITY;
         return ui::faded(missed ? theme.text_error : normal, opacity * visibility);
      };
      const bool written = not piece.values.empty();
      std::vector<WrittenGroup> groups;
      for (std::size_t step = line.first; step < line.first + line.count; ++step)
      {
         std::vector<SpelledNote> notes;
         for (const NoteOctave& note : piece.steps.at(step))
         {
            notes.push_back(spellInKey(note, piece.key_signature));
         }
         const float x = x_of(step);
         const auto position = [](const SpelledNote& note) { return mapNoteToStaffIndex(note.note); };
         const auto [lowest, highest] = std::ranges::minmax(notes, {}, position);
         const float ledger = SHEET_SCALE * LEDGER_WIDTH * (written ? 0.8f : 1.f);
         const sf::Color ledger_color = color_of(step, theme.ledger);
         for (int ledger_line = BOTTOM_LINE - 2; ledger_line >= position(lowest); ledger_line -= 2)
         {
            rule({{x - (ledger / 2.f), y_of(ledger_line) - (SHEET_RULE / 2.f)}, {ledger, SHEET_RULE}}, ledger_color);
         }
         for (int ledger_line = TOP_LINE + 2; ledger_line <= position(highest); ledger_line += 2)
         {
            rule({{x - (ledger / 2.f), y_of(ledger_line) - (SHEET_RULE / 2.f)}, {ledger, SHEET_RULE}}, ledger_color);
         }
         sf::Transform place = small;
         place.translate({((x - SHEET_LEFT) / SHEET_SCALE) - NOTE_X, 0.f});
         // Whole notes if the file does not say how they are written;
         // otherwise only the accidentals, and the notes below.
         drawNotes(target, notes, color_of(step, theme.note), place, not written);
         if (written)
         {
            addWrittenGroups(groups, piece, step, x, y_of);
         }
      }
      joinBeams(groups, line.bars);
      for (const WrittenGroup& group : groups)
      {
         drawWrittenGroup(target, group, groups, color_of(group.step, theme.note), y_of);
      }
   }
}

sf::Vector2f StaffView::centerOf(std::span<const SpelledNote> notes)
{
   const auto position = [](const SpelledNote& note) { return mapNoteToStaffIndex(note.note); };
   const auto [lowest, highest] = std::ranges::minmax(notes, {}, position);
   return {NOTE_X, (staffY(position(lowest)) + staffY(position(highest))) / 2.f};
}

void StaffView::drawTexts(sf::RenderTarget& target, const PracticeSession& session)
{
   const auto draw = [&](std::string_view text, float size, float top,
                         ui::Label::ColorRole color, bool bold) {
      ui::Label label{text, size, color, bold};
      label.placeCentered(CENTER_X, top);
      target.draw(label);
   };
   using theme::Theme;
   draw(session.title(), 24.f, TITLE_TOP, &Theme::text_title, true);
   draw(session.detail(), 14.f, DETAIL_TOP, &Theme::text_muted, false);
   draw(hintFor(session.exercise()), 15.f, HINT_TOP, &Theme::text_secondary, false);
   draw("Backspace: finish", 13.f, SECOND_HINT_TOP, &Theme::text_muted, false);
}

void StaffView::drawSprint(
   sf::RenderTarget& target,
   const PracticeSession& session,
   PracticeSession::TimePoint now)
{
   if (not session.isSprint())
   {
      return;
   }
   if (session.phase(now) == PracticeSession::Phase::COUNTDOWN)
   {
      const int seconds = static_cast<int>(std::ceil(session.secondsUntilStart(now)));
      ui::Label countdown{std::to_string(seconds), 110.f, &theme::Theme::note, true};
      countdown.placeCentered(NOTE_X, COUNTDOWN_TOP);
      target.draw(countdown);
   }

   const float left = session.secondsLeft(now);
   ui::Label timer{
      std::to_string(static_cast<int>(std::ceil(left))) + " s",
      30.f,
      left <= SPRINT_FINAL_SECONDS ? &theme::Theme::text_error : &theme::Theme::text_primary,
      true};
   timer.placeLeft(ui::CANVAS_MARGIN, TITLE_TOP);
   target.draw(timer);
   ui::Label score{
      std::to_string(session.answers().size()) + " answered",
      16.f,
      &theme::Theme::text_secondary};
   score.placeLeft(ui::CANVAS_MARGIN, TITLE_TOP + 38.f);
   target.draw(score);
}

void StaffView::drawReveal(
   sf::RenderTarget& target,
   const PracticeSession& session,
   PracticeSession::TimePoint now)
{
   if (not session.isRevealed(now))
   {
      return;
   }
   std::vector<ui::FretMarker> markers;
   for (const FretPlace& place : session.places())
   {
      markers.push_back({.place = place, .color = theme::current().marker});
   }
   const float opacity = std::min(session.revealSeconds(now) / REVEAL_FADE_SECONDS, 1.f);
   ui::drawFretboard(target, FRETBOARD_AREA, markers, opacity);
}

void StaffView::drawStaff(sf::RenderTarget& target, const Exercise& exercise)
{
   const theme::Theme& theme = theme::current();
   for (int line = BOTTOM_LINE; line <= TOP_LINE; line += 2)
   {
      drawLine(target, line, STAFF_LEFT, STAFF_WIDTH, theme.staff);
   }

   sf::Text clef = makeGlyph(glyphs::CLEF, GLYPH_SIZE, theme.clef);
   clef.setPosition({CLEF_X, CLEF_Y});
   target.draw(clef);

   if (const KeySignature* signature = keySignatureOf(exercise))
   {
      const KeySignature& key = *signature;
      sf::Text accidental =
         makeGlyph(accidentalGlyph(key.accidental), ACCIDENTAL_SIZE, theme.clef);
      float x = KEY_SIGNATURE_X;
      for (const NoteOctave& position : key.positions)
      {
         accidental.setPosition(
            {x, notePosition(position, 0.f).y - NOTE_CENTER.y + ACCIDENTAL_OFFSET.y});
         target.draw(accidental);
         x += KEY_SIGNATURE_SPACING;
      }
   }
}

void StaffView::drawLedgerLines(
   sf::RenderTarget& target,
   std::span<const SpelledNote> notes,
   sf::Color color,
   const sf::RenderStates& states)
{
   const auto position = [](const SpelledNote& note) { return mapNoteToStaffIndex(note.note); };
   const auto [lowest, highest] = std::ranges::minmax(notes, {}, position);
   // Long enough for note heads that were shifted aside.
   std::vector<NoteOctave> heads;
   std::ranges::transform(notes, std::back_inserter(heads), &SpelledNote::note);
   const float width = LEDGER_WIDTH + std::ranges::max(noteOffsets(heads));
   const float left = NOTE_X - (LEDGER_WIDTH / 2.f);
   for (int line = BOTTOM_LINE - 2; line >= position(lowest); line -= 2)
   {
      drawLine(target, line, left, width, color, states);
   }
   for (int line = TOP_LINE + 2; line <= position(highest); line += 2)
   {
      drawLine(target, line, left, width, color, states);
   }
}

void StaffView::drawNotes(
   sf::RenderTarget& target,
   std::span<const SpelledNote> notes,
   sf::Color color,
   const sf::RenderStates& states,
   bool with_heads)
{
   std::vector<NoteOctave> positions;
   std::ranges::transform(notes, std::back_inserter(positions), &SpelledNote::note);
   const std::vector<float> offsets = noteOffsets(positions);
   const std::vector<int> columns = accidentalColumns(notes);

   sf::Text head = makeGlyph(NOTE_GLYPH, GLYPH_SIZE, color);
   for (std::size_t i = 0; i < notes.size(); ++i)
   {
      const sf::Vector2f origin = notePosition(positions.at(i), offsets.at(i)) - NOTE_CENTER;
      head.setPosition(origin);
      if (with_heads)
      {
         target.draw(head, states);
      }
      if (notes[i].accidental.has_value())
      {
         // Accidentals stand to the left of every note head, also of those
         // that were shifted aside.
         sf::Text accidental =
            makeGlyph(accidentalGlyph(*notes[i].accidental), ACCIDENTAL_SIZE, color);
         const float column = static_cast<float>(columns.at(i)) * ACCIDENTAL_COLUMN_STEP;
         accidental.setPosition(
            notePosition(positions.at(i), -column) - NOTE_CENTER + ACCIDENTAL_OFFSET);
         target.draw(accidental, states);
      }
   }
}

void StaffView::drawGlow(
   sf::RenderTarget& target,
   const std::vector<NoteOctave>& notes,
   const Style& style,
   float intensity) const
{
   const std::vector<float> offsets = noteOffsets(notes);
   sf::Sprite glow{m_glow_texture};
   glow.setOrigin(GLOW_TEXTURE_SIZE / 2.f);
   glow.setColor(ui::faded(theme::current().glow, intensity * style.opacity));
   for (std::size_t i = 0; i < notes.size(); ++i)
   {
      glow.setPosition(notePosition(notes.at(i), offsets.at(i)));
      target.draw(glow, sf::RenderStates{style.transform});
   }
}

void StaffView::drawGhosts(
   sf::RenderTarget& target,
   std::span<const SpelledNote> notes,
   float intensity) const
{
   if (notes.empty())
   {
      return;
   }

   // Composite the whole layer once, at the target's resolution, so that
   // overlapping shapes do not accumulate opacity.
   if (m_ghost_texture.getSize() != target.getSize())
   {
      bs_assert(m_ghost_texture.resize(target.getSize()), "Could not create the ghost texture");
   }
   m_ghost_texture.setView(target.getView());
   m_ghost_texture.clear(sf::Color::Transparent);
   const sf::Color color = theme::current().ghost;
   drawLedgerLines(m_ghost_texture, notes, color);
   drawNotes(m_ghost_texture, notes, color);
   m_ghost_texture.display();

   sf::Sprite ghosts{m_ghost_texture.getTexture()};
   ghosts.setColor(withAlpha(sf::Color::White, GHOST_ALPHA * intensity));
   const sf::View view = target.getView();
   target.setView(sf::View{sf::FloatRect{{0.f, 0.f}, sf::Vector2f{target.getSize()}}});
   target.draw(ghosts);
   target.setView(view);
}
