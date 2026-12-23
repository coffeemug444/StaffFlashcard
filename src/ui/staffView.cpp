#include "staffView.hpp"

#include "bs_assert.hpp"
#include "music/glyphs.hpp"
#include "ui/animation.hpp"
#include "ui/canvas.hpp"
#include "ui/fretboardView.hpp"
#include "ui/text.hpp"
#include "ui/theme.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>

namespace
{

constexpr float CENTER_X = ui::CANVAS_SIZE.x / 2.f;
constexpr float STAFF_LEFT = 220.f;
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

// Notes stay clear of the longest key signature.
constexpr float NOTE_X = 560.f;
constexpr float ADJACENT_NOTE_OFFSET = 36.f;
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
   return std::holds_alternative<ChordPractice>(exercise)
             ? "Play the chord shown on the staff"
             : "Play the note shown on the staff";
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
   drawStaff(target, session.exercise());
   drawReveal(target, session, now);
   drawSprint(target, session, now);
   if (session.notes().empty() or session.phase(now) == PracticeSession::Phase::COUNTDOWN)
   {
      return;
   }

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

sf::Vector2f StaffView::centerOf(std::span<const SpelledNote> notes)
{
   const auto position = [](const SpelledNote& note) { return mapNoteToStaffIndex(note.note); };
   const auto [lowest, highest] = std::ranges::minmax(notes, {}, position);
   return {NOTE_X, (staffY(position(lowest)) + staffY(position(highest))) / 2.f};
}

float StaffView::heightOf(std::span<const SpelledNote> notes)
{
   const auto position = [](const SpelledNote& note) { return mapNoteToStaffIndex(note.note); };
   const auto [lowest, highest] = std::ranges::minmax(notes, {}, position);
   return staffY(position(lowest)) - staffY(position(highest));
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
   draw(std::holds_alternative<Freeplay>(session.exercise())
           ? "Backspace: finish"
           : "Hold the open low E: skip     Backspace: finish",
        13.f, SECOND_HINT_TOP, &Theme::text_muted, false);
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
      std::to_string(session.score()) + " answered",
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

   if (const auto* freeplay = std::get_if<Freeplay>(&exercise))
   {
      const KeySignature& key = freeplay->key_signature;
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
   const float left = NOTE_X - (LEDGER_WIDTH / 2.f);
   for (int line = BOTTOM_LINE - 2; line >= position(lowest); line -= 2)
   {
      drawLine(target, line, left, LEDGER_WIDTH, color, states);
   }
   for (int line = TOP_LINE + 2; line <= position(highest); line += 2)
   {
      drawLine(target, line, left, LEDGER_WIDTH, color, states);
   }
}

void StaffView::drawNotes(
   sf::RenderTarget& target,
   std::span<const SpelledNote> notes,
   sf::Color color,
   const sf::RenderStates& states)
{
   std::vector<NoteOctave> positions;
   std::ranges::transform(notes, std::back_inserter(positions), &SpelledNote::note);
   const std::vector<float> offsets = noteOffsets(positions);

   sf::Text head = makeGlyph(NOTE_GLYPH, GLYPH_SIZE, color);
   for (std::size_t i = 0; i < notes.size(); ++i)
   {
      const sf::Vector2f origin = notePosition(positions.at(i), offsets.at(i)) - NOTE_CENTER;
      head.setPosition(origin);
      target.draw(head, states);
      if (notes[i].accidental.has_value())
      {
         sf::Text accidental =
            makeGlyph(accidentalGlyph(*notes[i].accidental), ACCIDENTAL_SIZE, color);
         accidental.setPosition(origin + ACCIDENTAL_OFFSET);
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
   glow.setColor(ui::faded(style.glow, intensity * style.opacity));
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
