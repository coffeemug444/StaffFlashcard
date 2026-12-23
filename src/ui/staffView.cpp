#include "staffView.hpp"

#include "bs_assert.hpp"
#include "music/glyphs.hpp"
#include "ui/font.hpp"
#include "ui/text.hpp"
#include "ui/theme.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <utility>

namespace
{

constexpr sf::Vector2f PRACTICE_SIZE{270.f, 510.f};
constexpr sf::Vector2f FREEPLAY_SIZE{412.f, 510.f};

// Glyph positions are relative to the size of the staff glyph.
constexpr float STAFF_HEIGHT = 200.f;
constexpr float STAFF_TOP = 50.f;
constexpr float STAFF_Y = STAFF_TOP + (STAFF_HEIGHT * 0.35f);
constexpr float STAFF_STEP = STAFF_HEIGHT * 0.167f / 2.f;
constexpr float CLEF_X = STAFF_HEIGHT * 0.8f;
constexpr float NOTE_X = STAFF_HEIGHT * 0.4f;
constexpr float LOWEST_NOTE_Y = STAFF_TOP + (STAFF_HEIGHT * 0.85f);
constexpr float ADJACENT_NOTE_OFFSET = STAFF_HEIGHT * 0.18f;
constexpr sf::Vector2f ACCIDENTAL_OFFSET{STAFF_HEIGHT * 0.15f, STAFF_HEIGHT * 0.32f};

constexpr float LEDGER_X = STAFF_HEIGHT * 0.5f;
constexpr float LEDGER_DOWN_Y = STAFF_TOP + (STAFF_HEIGHT * 1.185f);
constexpr float LEDGER_UP_Y = STAFF_TOP + (STAFF_HEIGHT * 0.170f);
constexpr float LEDGER_SPACING = STAFF_HEIGHT * 0.165f;
constexpr sf::Vector2f LEDGER_SCALE{0.8f, 1.f};
// The staff positions of the first ledger line on each side.
constexpr int FIRST_LEDGER_DOWN = 5;
constexpr int FIRST_LEDGER_UP = 17;

constexpr float KEY_SIGNATURE_X = 106.f;
constexpr float KEY_SIGNATURE_SPACING = 22.f;
constexpr float FREEPLAY_NOTE_OFFSET = 30.f;

constexpr float TITLE_TOP = 10.f;
constexpr float DETAIL_TOP = 32.f;
constexpr float HINT_TOP = 466.f;
constexpr float SECOND_HINT_TOP = 484.f;

constexpr sf::Color TITLE_COLOR{125, 205, 255};
constexpr sf::Color STAFF_COLOR{95, 130, 235};
constexpr sf::Color LEDGER_COLOR{70, 100, 190};
constexpr sf::Color NOTE_COLOR{255, 215, 90};
constexpr sf::Color GLOW_COLOR{165, 255, 160};
constexpr sf::Color GHOST_COLOR{160, 195, 255};
constexpr float GHOST_ALPHA = 90.f;
constexpr float PARTIAL_MATCH_INTENSITY = 0.65f;

sf::Color withAlpha(sf::Color color, float alpha)
{
   color.a = static_cast<std::uint8_t>(alpha);
   return color;
}

sf::Text makeGlyph(const sf::String& glyph, sf::Vector2f position, sf::Color color)
{
   sf::Text text{ui::font(), glyph, static_cast<unsigned>(STAFF_HEIGHT)};
   text.setPosition(position);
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

std::string_view hintFor(const Exercise& exercise)
{
   if (std::holds_alternative<Freeplay>(exercise))
   {
      return "Play any note to see it on the staff";
   }
   return std::holds_alternative<ChordPractice>(exercise)
             ? "Play the chord shown on the staff"
             : "Play the note shown on the staff";
}

sf::Vector2f notePosition(NoteOctave note, float x_offset)
{
   return {
      NOTE_X + x_offset,
      LOWEST_NOTE_Y - (static_cast<float>(mapNoteToStaffIndex(note)) * STAFF_STEP),
   };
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

// Ledger lines are two staff positions apart, and there are glyphs for 1 to 3.
int ledgerLineCount(int positions_beyond_first)
{
   return positions_beyond_first < 0 ? 0 : std::min((positions_beyond_first / 2) + 1, 3);
}

void drawLedgerGlyph(sf::RenderTarget& target, int line_count, float x_offset, float y)
{
   constexpr std::array GLYPHS = {
      glyphs::STAFF_SINGLE, glyphs::STAFF_DOUBLE, glyphs::STAFF_TRIPLE};
   if (line_count == 0)
   {
      return;
   }
   sf::Text ledger =
      makeGlyph(GLYPHS.at(line_count - 1), {LEDGER_X + x_offset, y}, LEDGER_COLOR);
   ledger.setScale(LEDGER_SCALE);
   target.draw(ledger);
}

float noteAreaOffset(const Exercise& exercise)
{
   const auto* freeplay = std::get_if<Freeplay>(&exercise);
   if (freeplay == nullptr)
   {
      return 0.f;
   }
   const auto accidentals = static_cast<float>(freeplay->key_signature.positions.size());
   return FREEPLAY_NOTE_OFFSET + (accidentals * KEY_SIGNATURE_SPACING);
}

} // namespace

StaffView::StaffView()
   : m_note{makeGlyph(sf::String{' '} + sf::String{glyphs::WHOLE_NOTE}, {}, NOTE_COLOR)}
   , m_accidental{ui::font(), "", static_cast<unsigned>(STAFF_HEIGHT * 0.8f)}
{
}

sf::Vector2f StaffView::sizeFor(const Exercise& exercise)
{
   return std::holds_alternative<Freeplay>(exercise) ? FREEPLAY_SIZE : PRACTICE_SIZE;
}

void StaffView::draw(
   sf::RenderTarget& target,
   const PracticeSession& session,
   PracticeSession::TimePoint now) const
{
   const sf::Vector2f view_size = sizeFor(session.exercise());
   drawTexts(target, session, view_size.x / 2.f);
   drawStaff(target, session.exercise());
   if (session.notes().empty())
   {
      return;
   }

   const float x_offset = noteAreaOffset(session.exercise());
   drawLedgerLines(target, session.notes(), x_offset);

   const float intensity = session.feedbackIntensity(now);
   if (intensity > 0.f)
   {
      if (session.feedback() == PracticeSession::Feedback::CORRECT)
      {
         std::vector<NoteOctave> notes;
         std::ranges::transform(
            session.notes(), std::back_inserter(notes), &SpelledNote::note);
         drawGlow(target, notes, intensity, x_offset);
      }
      else
      {
         drawGlow(
            target, session.matchedNotes(), intensity * PARTIAL_MATCH_INTENSITY, x_offset);
         drawGhosts(target, session.ghostNotes(), intensity, view_size);
      }
   }
   drawNotes(target, session.notes(), NOTE_COLOR, x_offset);
}

void StaffView::drawTexts(
   sf::RenderTarget& target,
   const PracticeSession& session,
   float center_x)
{
   const auto draw = [&](sf::Text text, float top) {
      ui::placeCentered(text, center_x, top);
      target.draw(text);
   };
   draw(ui::makeText(session.title(), 20, TITLE_COLOR, true), TITLE_TOP);
   draw(ui::makeText(session.detail(), 12, theme::TEXT_MUTED), DETAIL_TOP);
   draw(ui::makeText(hintFor(session.exercise()), 12, theme::TEXT_MUTED), HINT_TOP);
   draw(ui::makeText("Backspace: change setup", 12, theme::TEXT_MUTED), SECOND_HINT_TOP);
}

void StaffView::drawStaff(sf::RenderTarget& target, const Exercise& exercise) const
{
   const auto* freeplay = std::get_if<Freeplay>(&exercise);
   const std::size_t staff_glyph_count = freeplay != nullptr ? 3 : 2;

   target.draw(makeGlyph(glyphs::CLEF, {CLEF_X, STAFF_Y}, STAFF_COLOR));
   target.draw(
      makeGlyph(std::u32string(staff_glyph_count, glyphs::STAFF), {0.f, STAFF_Y}, STAFF_COLOR));
   if (freeplay != nullptr)
   {
      drawKeySignature(target, freeplay->key_signature);
   }
}

void StaffView::drawKeySignature(
   sf::RenderTarget& target,
   const KeySignature& key_signature) const
{
   sf::Text accidental = m_accidental;
   accidental.setString(accidentalGlyph(key_signature.accidental));
   accidental.setFillColor(STAFF_COLOR);
   float x = KEY_SIGNATURE_X;
   for (const NoteOctave& position : key_signature.positions)
   {
      accidental.setPosition({x, notePosition(position, 0.f).y + ACCIDENTAL_OFFSET.y});
      target.draw(accidental);
      x += KEY_SIGNATURE_SPACING;
   }
}

void StaffView::drawLedgerLines(
   sf::RenderTarget& target,
   std::span<const SpelledNote> notes,
   float x_offset)
{
   const auto [lowest, highest] = std::ranges::minmax(
      notes, {}, [](const SpelledNote& note) { return mapNoteToStaffIndex(note.note); });

   const int down = ledgerLineCount(FIRST_LEDGER_DOWN - mapNoteToStaffIndex(lowest.note));
   drawLedgerGlyph(target, down, x_offset, LEDGER_DOWN_Y);

   // The glyph's lowest line stays next to the staff, so more lines start higher.
   const int up = ledgerLineCount(mapNoteToStaffIndex(highest.note) - FIRST_LEDGER_UP);
   drawLedgerGlyph(
      target, up, x_offset, LEDGER_UP_Y - (static_cast<float>(up - 1) * LEDGER_SPACING));
}

void StaffView::drawNotes(
   sf::RenderTarget& target,
   std::span<const SpelledNote> notes,
   sf::Color color,
   float x_offset) const
{
   std::vector<NoteOctave> positions;
   std::ranges::transform(notes, std::back_inserter(positions), &SpelledNote::note);
   const std::vector<float> offsets = noteOffsets(positions);

   sf::Text head = m_note;
   head.setFillColor(color);
   sf::Text accidental = m_accidental;
   accidental.setFillColor(color);
   for (std::size_t i = 0; i < notes.size(); ++i)
   {
      const sf::Vector2f position = notePosition(positions.at(i), offsets.at(i) + x_offset);
      head.setPosition(position);
      target.draw(head);
      if (notes[i].accidental.has_value())
      {
         accidental.setString(accidentalGlyph(*notes[i].accidental));
         accidental.setPosition(position + ACCIDENTAL_OFFSET);
         target.draw(accidental);
      }
   }
}

void StaffView::drawGlow(
   sf::RenderTarget& target,
   const std::vector<NoteOctave>& notes,
   float intensity,
   float x_offset) const
{
   struct GlowPass
   {
      float thickness;
      float alpha;
   };
   constexpr std::array<GlowPass, 3> GLOW_PASSES = {{
      {12.f, 24.f},
      {7.f, 42.f},
      {3.f, 76.f},
   }};

   const std::vector<float> offsets = noteOffsets(notes);
   sf::Text glow = m_note;
   glow.setFillColor(sf::Color::Transparent);
   for (std::size_t i = 0; i < notes.size(); ++i)
   {
      glow.setPosition(notePosition(notes.at(i), offsets.at(i) + x_offset));
      for (const GlowPass& pass : GLOW_PASSES)
      {
         glow.setOutlineThickness(pass.thickness);
         glow.setOutlineColor(withAlpha(GLOW_COLOR, pass.alpha * intensity));
         target.draw(glow);
      }
   }
}

void StaffView::drawGhosts(
   sf::RenderTarget& target,
   std::span<const SpelledNote> notes,
   float intensity,
   sf::Vector2f view_size) const
{
   if (notes.empty())
   {
      return;
   }

   const sf::Vector2u texture_size{view_size};
   if (m_ghost_texture.getSize() != texture_size)
   {
      bs_assert(m_ghost_texture.resize(texture_size), "Could not create the ghost texture");
   }

   // Composite the whole layer once so that overlapping glyphs do not
   // accumulate opacity.
   m_ghost_texture.clear(sf::Color::Transparent);
   const bool near_staff = std::ranges::any_of(notes, [](const SpelledNote& note) {
      const int position = mapNoteToStaffIndex(note.note);
      return position >= 0 and position <= MAX_STAFF_POSITION + 1;
   });
   if (near_staff)
   {
      drawLedgerLines(m_ghost_texture, notes, 0.f);
   }
   drawNotes(m_ghost_texture, notes, GHOST_COLOR, 0.f);
   m_ghost_texture.display();

   sf::Sprite ghosts{m_ghost_texture.getTexture()};
   ghosts.setColor(withAlpha(sf::Color::White, GHOST_ALPHA * intensity));
   target.draw(ghosts);
}
