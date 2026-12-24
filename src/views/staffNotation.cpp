#include "staffNotation.hpp"

#include "music/glyphs.hpp"
#include "ui/text.hpp"

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <utility>

namespace notation
{

namespace
{

constexpr float LOWEST_NOTE_Y = 442.f; // of staff position 0
constexpr float LINE_THICKNESS = 2.5f;

// Glyph sizes, and the offsets from a glyph's text origin.
constexpr float GLYPH_SIZE = 200.f;
constexpr float ACCIDENTAL_SIZE = 160.f;
constexpr float CLEF_Y = 120.f;
constexpr sf::Vector2f ACCIDENTAL_OFFSET{30.f, 64.f}; // from the note's origin
// Accidentals are about five staff positions tall. Closer ones go side by side.
constexpr int ACCIDENTAL_CLEARANCE = 6;
constexpr float ACCIDENTAL_COLUMN_STEP = 32.f;
// Almost the width of a note head, so that neighbours just touch.
constexpr float ADJACENT_NOTE_OFFSET = 52.f;

const sf::String NOTE_GLYPH = sf::String{' '} + sf::String{glyphs::WHOLE_NOTE};

sf::Text makeGlyph(const sf::String& glyph, float size, sf::Color color)
{
   sf::Text text = ui::makeText(glyph, size);
   text.setFillColor(color);
   return text;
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

int staffPosition(const SpelledNote& note)
{
   return mapNoteToStaffIndex(note.note);
}

std::vector<NoteOctave> pitchesOf(std::span<const SpelledNote> notes)
{
   std::vector<NoteOctave> pitches;
   std::ranges::transform(notes, std::back_inserter(pitches), &SpelledNote::note);
   return pitches;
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

} // namespace

float staffY(int staff_position)
{
   return LOWEST_NOTE_Y - (static_cast<float>(staff_position) * STAFF_STEP);
}

sf::Vector2f notePosition(NoteOctave note, float x_offset)
{
   return {NOTE_X + x_offset, staffY(mapNoteToStaffIndex(note))};
}

sf::Vector2f centerOf(std::span<const SpelledNote> notes)
{
   const auto [lowest, highest] = std::ranges::minmax(notes, {}, staffPosition);
   return {NOTE_X, (staffY(staffPosition(lowest)) + staffY(staffPosition(highest))) / 2.f};
}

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

sf::Text makeNoteHead(sf::Color color)
{
   return makeGlyph(NOTE_GLYPH, GLYPH_SIZE, color);
}

void drawLine(
   sf::RenderTarget& target,
   int staff_position,
   float left,
   float width,
   sf::Color color,
   const sf::RenderStates& states)
{
   sf::RectangleShape line{{width, LINE_THICKNESS}};
   line.setPosition({left, staffY(staff_position) - (LINE_THICKNESS / 2.f)});
   line.setFillColor(color);
   target.draw(line, states);
}

void drawClef(
   sf::RenderTarget& target, float x, sf::Color color, const sf::RenderStates& states)
{
   sf::Text clef = makeGlyph(glyphs::CLEF, GLYPH_SIZE, color);
   clef.setPosition({x, CLEF_Y});
   target.draw(clef, states);
}

void drawKeySignature(
   sf::RenderTarget& target,
   const KeySignature& key,
   float x,
   sf::Color color,
   const sf::RenderStates& states)
{
   sf::Text sign = makeGlyph(accidentalGlyph(key.accidental), ACCIDENTAL_SIZE, color);
   for (const NoteOctave& position : key.positions)
   {
      sign.setPosition(
         {x, staffY(mapNoteToStaffIndex(position)) - NOTE_CENTER.y + ACCIDENTAL_OFFSET.y});
      target.draw(sign, states);
      x += KEY_SIGNATURE_SPACING;
   }
}

void drawLedgerLines(
   sf::RenderTarget& target,
   std::span<const SpelledNote> notes,
   sf::Color color,
   const sf::RenderStates& states)
{
   const auto [lowest, highest] = std::ranges::minmax(notes, {}, staffPosition);
   const float width = LEDGER_WIDTH + std::ranges::max(noteOffsets(pitchesOf(notes)));
   const float left = NOTE_X - (LEDGER_WIDTH / 2.f);
   for (int line = BOTTOM_LINE - 2; line >= staffPosition(lowest); line -= 2)
   {
      drawLine(target, line, left, width, color, states);
   }
   for (int line = TOP_LINE + 2; line <= staffPosition(highest); line += 2)
   {
      drawLine(target, line, left, width, color, states);
   }
}

void drawNotes(
   sf::RenderTarget& target,
   std::span<const SpelledNote> notes,
   sf::Color color,
   const sf::RenderStates& states,
   bool with_heads)
{
   const std::vector<NoteOctave> pitches = pitchesOf(notes);
   const std::vector<float> offsets = noteOffsets(pitches);
   const std::vector<int> columns = accidentalColumns(notes);

   sf::Text head = makeNoteHead(color);
   for (std::size_t i = 0; i < notes.size(); ++i)
   {
      head.setPosition(notePosition(pitches.at(i), offsets.at(i)) - NOTE_CENTER);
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
            notePosition(pitches.at(i), -column) - NOTE_CENTER + ACCIDENTAL_OFFSET);
         target.draw(accidental, states);
      }
   }
}

} // namespace notation
