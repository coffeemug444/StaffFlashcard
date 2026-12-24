#pragma once

#include "music/note.hpp"
#include "music/scales.hpp"
#include "ui/canvas.hpp"

#include <SFML/Graphics.hpp>

#include <span>
#include <vector>

// What the big staff of the drills and the small staff of a sheet have in
// common: where things are on a treble staff, and how notes, accidentals, the
// clef and a key signature are drawn. Everything is in the coordinates of the
// big staff; a sheet draws the same through a transform that makes it small.
namespace notation
{

// Staff positions count lines and spaces upwards.
inline constexpr float STAFF_STEP = 16.7f; // from one position to the next
inline constexpr int BOTTOM_LINE = 7;
inline constexpr int TOP_LINE = 15;
inline constexpr float LEDGER_WIDTH = 92.f;
inline constexpr float KEY_SIGNATURE_SPACING = 22.f; // from one sign to the next

// Where notes are drawn unless they are moved by a transform.
inline constexpr float NOTE_X = ui::CANVAS_SIZE.x / 2.f;
// From the text origin of a note head to its center.
inline constexpr sf::Vector2f NOTE_CENTER{97.5f, 222.f};

float staffY(int staff_position);
// The center of the note head.
sf::Vector2f notePosition(NoteOctave note, float x_offset);
// The center of the note heads.
sf::Vector2f centerOf(std::span<const SpelledNote> notes);
// How far each note head is moved sideways: every other note of adjacent
// staff positions (seconds), so that the heads do not overlap.
std::vector<float> noteOffsets(std::span<const NoteOctave> notes);

// The head of a whole note.
sf::Text makeNoteHead(sf::Color color);

// A staff line or a ledger line.
void drawLine(
   sf::RenderTarget& target,
   int staff_position,
   float left,
   float width,
   sf::Color color,
   const sf::RenderStates& states = {});
void drawClef(
   sf::RenderTarget& target, float x, sf::Color color, const sf::RenderStates& states = {});
void drawKeySignature(
   sf::RenderTarget& target,
   const KeySignature& key,
   float x,
   sf::Color color,
   const sf::RenderStates& states = {});
// The ledger lines that the notes need, long enough for heads that were moved
// sideways.
void drawLedgerLines(
   sf::RenderTarget& target,
   std::span<const SpelledNote> notes,
   sf::Color color,
   const sf::RenderStates& states = {});
// Whole notes with their accidentals, or only the accidentals.
void drawNotes(
   sf::RenderTarget& target,
   std::span<const SpelledNote> notes,
   sf::Color color,
   const sf::RenderStates& states = {},
   bool with_heads = true);

} // namespace notation
