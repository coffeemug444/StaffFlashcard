#include "staff.hpp"

#include "music/glyphs.hpp"
#include "ui/font.hpp"
#include "ui/text.hpp"
#include "ui/theme.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <random>
#include <string>

namespace
{

constexpr int32_t TIMEOUT_MILLISECONDS = 500;
constexpr float HEIGHT_OFFSET = 50.f;
constexpr int CORRECT_GUESSES_TO_ADVANCE = 3;
constexpr int MAX_STAFF_POSITION = 21;
constexpr float FEEDBACK_HOLD_MILLISECONDS = 120.f;
constexpr float FEEDBACK_FADE_MILLISECONDS = 220.f;
constexpr std::uint8_t GHOST_NOTE_ALPHA = 90;
constexpr std::uint8_t GHOST_LEDGER_ALPHA = 50;

} // namespace

Staff::Staff(sf::Vector2f view_size, float staff_height)
   : m_view_size{view_size}
   , m_height{staff_height}
   , m_y1{m_height * 0.05f}
   , m_note_height{m_height * 0.167f}
   , m_set_name{ui::makeText("", 20, sf::Color{125, 205, 255}, true)}
   , m_hint{ui::makeText(
        "Play the note shown on the staff", 12, theme::TEXT_MUTED)}
   , m_hint_secondary{ui::makeText(
        "Backspace: change setup", 12, theme::TEXT_MUTED)}
   , m_cleff{ui::font(), std::wstring{glyphs::CLEF}, static_cast<unsigned>(staff_height)}
   , m_lines{ui::font(), std::wstring(2, glyphs::STAFF), static_cast<unsigned>(staff_height)}
   , m_extended_down_1_staff{
        ui::font(), std::wstring{glyphs::STAFF_SINGLE}, static_cast<unsigned>(staff_height)}
   , m_extended_down_2_staff{
        ui::font(), std::wstring{glyphs::STAFF_DOUBLE}, static_cast<unsigned>(staff_height)}
   , m_extended_down_3_staff{
        ui::font(), std::wstring{glyphs::STAFF_TRIPLE}, static_cast<unsigned>(staff_height)}
   , m_extended_up_1_staff{
        ui::font(), std::wstring{glyphs::STAFF_SINGLE}, static_cast<unsigned>(staff_height)}
   , m_extended_up_2_staff{
        ui::font(), std::wstring{glyphs::STAFF_DOUBLE}, static_cast<unsigned>(staff_height)}
   , m_extended_up_3_staff{
        ui::font(), std::wstring{glyphs::STAFF_TRIPLE}, static_cast<unsigned>(staff_height)}
   , m_note{ui::font(), std::wstring{' '} + glyphs::WHOLE_NOTE, static_cast<unsigned>(staff_height)}
   , m_modifier{ui::font(), std::wstring{' '}, static_cast<unsigned>(staff_height * 0.8f)}
{
   m_cleff.setPosition({staff_height * 0.8f, HEIGHT_OFFSET + (staff_height * 0.35f)});
   m_lines.setPosition({0.f, HEIGHT_OFFSET + (staff_height * 0.35f)});

   const sf::Color staff_color{95, 130, 235};
   const sf::Color ledger_color{70, 100, 190};
   m_cleff.setFillColor(staff_color);
   m_lines.setFillColor(staff_color);
   m_note.setFillColor(sf::Color{255, 215, 90});
   m_modifier.setFillColor(sf::Color{255, 215, 90});
   m_extended_down_1_staff.setFillColor(ledger_color);
   m_extended_down_2_staff.setFillColor(ledger_color);
   m_extended_down_3_staff.setFillColor(ledger_color);
   m_extended_up_1_staff.setFillColor(ledger_color);
   m_extended_up_2_staff.setFillColor(ledger_color);
   m_extended_up_3_staff.setFillColor(ledger_color);

   m_extended_down_1_staff.setPosition({staff_height * 0.5f, HEIGHT_OFFSET + (staff_height * 1.185f)});
   m_extended_down_1_staff.setScale({0.8f, 1.0f});
   m_extended_down_2_staff.setPosition({staff_height * 0.5f, HEIGHT_OFFSET + (staff_height * 1.185f)});
   m_extended_down_2_staff.setScale({0.8f, 1.0f});
   m_extended_down_3_staff.setPosition({staff_height * 0.5f, HEIGHT_OFFSET + (staff_height * 1.185f)});
   m_extended_down_3_staff.setScale({0.8f, 1.0f});

   m_extended_up_1_staff.setPosition({staff_height * 0.5f, HEIGHT_OFFSET + (staff_height * 0.170f)});
   m_extended_up_1_staff.setScale({0.8f, 1.0f});
   m_extended_up_2_staff.setPosition({staff_height * 0.5f, HEIGHT_OFFSET + (staff_height * 0.005f)});
   m_extended_up_2_staff.setScale({0.8f, 1.0f});
   m_extended_up_3_staff.setPosition({staff_height * 0.5f, HEIGHT_OFFSET - (staff_height * 0.160f)});
   m_extended_up_3_staff.setScale({0.8f, 1.0f});

   const float center_x = m_view_size.x / 2.f;
   ui::placeCentered(m_hint, center_x, 466.f);
   ui::placeCentered(m_hint_secondary, center_x, 484.f);
}

void Staff::setNotes(const std::vector<NoteSet>& note_sets)
{
   m_note_sets = note_sets;
   setRandomNote();
}

void Staff::drawCurrentNote()
{
   m_staff_position = mapNoteToStaffIndex(m_current_note);

   const float x = m_height * 0.4f;
   const float y =
      HEIGHT_OFFSET + m_y1 - ((m_staff_position * m_note_height) / 2.f) + (m_height * 0.8f);

   switch (getModifier(m_current_note.note))
   {
   case NoteModifier::FLAT:
      m_modifier.setString(std::wstring{glyphs::FLAT});
      m_modifier.setPosition({x + (m_height * 0.15f), y + (m_height * 0.25f)});
      break;
   case NoteModifier::SHARP:
      m_modifier.setString(std::wstring{glyphs::SHARP});
      m_modifier.setPosition({x + (m_height * 0.15f), y + (m_height * 0.32f)});
      break;
   case NoteModifier::NATURAL:
      m_modifier.setString("");
      break;
   }

   m_display_note = true;
   m_note.setPosition({x, y});
}

void Staff::setRandomNote()
{
   m_timeout = m_clock.getElapsedTime().asMilliseconds() + TIMEOUT_MILLISECONDS;

   static std::random_device rd;
   static std::mt19937 gen(rd());

   std::uniform_int_distribution<std::size_t> note_set_distr(0, m_note_sets.size() - 1);
   static std::vector<NoteOctave> prev_notes(3, NoteOctave{.note=Note::A, .octave=-1});

   const NoteOctave last_note = m_current_note;
   while (true)
   {
      const NoteSet& note_set = m_note_sets.at(note_set_distr(gen));
      m_set_name.setString(note_set.name);
      ui::placeCentered(m_set_name, m_view_size.x / 2.f, 14.f);

      std::uniform_int_distribution<std::size_t> note_distr(0, note_set.notes.size() - 1);
      m_current_note = note_set.notes.at(note_distr(gen));

      if (mapNoteToStaffIndex(m_current_note) > MAX_STAFF_POSITION)
      {
         continue; // off the staff
      }
      if (std::ranges::contains(prev_notes, m_current_note))
      {
         continue; // too recent
      }
      if (notesAreEnharmonic(m_current_note.note, last_note.note))
      {
         continue;
      }

      const std::optional<int> position = fretPositionFromName(note_set.name);
      if (position.has_value())
      {
         const int last_fret = fretOfNote(last_note, *position);
         const int current_fret = fretOfNote(m_current_note, *position);
         if (last_fret == current_fret)
         {
            continue; // don't have two notes on the same fret in a row
         }
      }

      break;
   }

   std::ranges::rotate(prev_notes, std::prev(prev_notes.end()));
   prev_notes.front() = m_current_note;

   drawCurrentNote();
   m_feedback = Feedback::NONE;
}

void Staff::setCorrectFeedback()
{
   m_feedback = Feedback::CORRECT;
   m_feedback_clock.restart();
}

void Staff::setIncorrectFeedback(int tone_index)
{
   const Note ghost_note = mapIndexToNote(tone_index);
   int best_position = 0;
   int best_distance = -1;
   for (int octave = 0; octave <= 3; ++octave)
   {
      const int position = mapNoteToStaffIndex({ghost_note, octave});
      if (position < 0 or position > MAX_STAFF_POSITION)
      {
         continue;
      }
      const int distance = position > m_staff_position
                              ? position - m_staff_position
                              : m_staff_position - position;
      if (best_distance < 0 or distance < best_distance)
      {
         best_distance = distance;
         best_position = position;
      }
   }

   m_ghost_tone_index = tone_index;
   m_ghost_staff_position = best_position;
   m_feedback = Feedback::INCORRECT;
   m_feedback_clock.restart();
}

void Staff::guessNote(int tone_index)
{
   const bool correct = tone_index == toneIndex(m_current_note.note);
   if (correct)
   {
      setCorrectFeedback();
   }
   else
   {
      setIncorrectFeedback(tone_index);
   }

   if (m_timeout > m_clock.getElapsedTime().asMilliseconds())
   {
      return;
   }

   if (correct)
   {
      ++m_correct_sequential_guesses;
      if (m_correct_sequential_guesses >= CORRECT_GUESSES_TO_ADVANCE)
      {
         setRandomNote();
         m_correct_sequential_guesses = 0;
      }
   }
   else
   {
      m_correct_sequential_guesses = 0;
   }
}

void Staff::cheat()
{
   guessNote(toneIndex(m_current_note.note));
}

float Staff::feedbackIntensity() const
{
   if (m_feedback == Feedback::NONE)
   {
      return 0.f;
   }

   const float elapsed =
      static_cast<float>(m_feedback_clock.getElapsedTime().asMilliseconds());
   if (elapsed <= FEEDBACK_HOLD_MILLISECONDS)
   {
      return 1.f;
   }
   return std::clamp(
      1.f - ((elapsed - FEEDBACK_HOLD_MILLISECONDS) / FEEDBACK_FADE_MILLISECONDS),
      0.f,
      1.f);
}

void Staff::drawGlow(sf::RenderTarget& target, float intensity) const
{
   struct GlowPass
   {
      float thickness;
      std::uint8_t alpha;
   };
   constexpr std::array<GlowPass, 3> GLOW_PASSES = {{
      {12.f, 18},
      {7.f, 30},
      {3.f, 55},
   }};

   sf::Text glow = m_note;
   glow.setFillColor(sf::Color::Transparent);
   for (const GlowPass& pass : GLOW_PASSES)
   {
      glow.setOutlineThickness(pass.thickness);
      glow.setOutlineColor(sf::Color{
         255,
         232,
         150,
         static_cast<std::uint8_t>(static_cast<float>(pass.alpha) * intensity),
      });
      target.draw(glow);
   }
}

void Staff::drawGhost(sf::RenderTarget& target, float intensity) const
{
   const float x = m_height * 0.4f;
   const float y =
      HEIGHT_OFFSET + m_y1 - ((m_ghost_staff_position * m_note_height) / 2.f)
      + (m_height * 0.8f);

   const auto ghost_alpha =
      static_cast<std::uint8_t>(static_cast<float>(GHOST_NOTE_ALPHA) * intensity);
   const auto ledger_alpha =
      static_cast<std::uint8_t>(static_cast<float>(GHOST_LEDGER_ALPHA) * intensity);

   drawLedgerLines(target, m_ghost_staff_position, ledger_alpha);

   const Note ghost_note = mapIndexToNote(m_ghost_tone_index);
   const sf::Color ghost_color{160, 195, 255, ghost_alpha};

   sf::Text ghost = m_note;
   ghost.setPosition({x, y});
   ghost.setFillColor(ghost_color);
   target.draw(ghost);

   switch (getModifier(ghost_note))
   {
   case NoteModifier::FLAT:
   {
      sf::Text modifier = m_modifier;
      modifier.setString(std::wstring{glyphs::FLAT});
      modifier.setPosition({x + (m_height * 0.15f), y + (m_height * 0.25f)});
      modifier.setFillColor(ghost_color);
      target.draw(modifier);
      break;
   }
   case NoteModifier::SHARP:
   {
      sf::Text modifier = m_modifier;
      modifier.setString(std::wstring{glyphs::SHARP});
      modifier.setPosition({x + (m_height * 0.15f), y + (m_height * 0.32f)});
      modifier.setFillColor(ghost_color);
      target.draw(modifier);
      break;
   }
   case NoteModifier::NATURAL:
      break;
   }
}

void Staff::drawLedgerLines(
   sf::RenderTarget& target,
   int staff_position,
   std::uint8_t alpha) const
{
   // Keep the original ledger-line visibility rules. For very low/high notes,
   // both a single and a triple ledger glyph are drawn at the shared position.
   const bool down_3 = staff_position <= 1;
   const bool down_2 = not down_3 and staff_position <= 3;
   const bool down_1 = not down_2 and staff_position <= 5;

   const bool up_3 = staff_position >= 21;
   const bool up_2 = not up_3 and staff_position >= 19;
   const bool up_1 = not up_2 and staff_position >= 17;

   const auto draw = [&](const sf::Text& ledger) {
      if (alpha == 255)
      {
         target.draw(ledger);
         return;
      }
      sf::Text faded = ledger;
      sf::Color color = faded.getFillColor();
      color.a = alpha;
      faded.setFillColor(color);
      target.draw(faded);
   };

   if (down_1)
   {
      draw(m_extended_down_1_staff);
   }
   if (down_2)
   {
      draw(m_extended_down_2_staff);
   }
   if (down_3)
   {
      draw(m_extended_down_3_staff);
   }
   if (up_1)
   {
      draw(m_extended_up_1_staff);
   }
   if (up_2)
   {
      draw(m_extended_up_2_staff);
   }
   if (up_3)
   {
      draw(m_extended_up_3_staff);
   }
}

void Staff::drawFeedback(sf::RenderTarget& target, float intensity) const
{
   if (intensity <= 0.f)
   {
      return;
   }
   switch (m_feedback)
   {
   case Feedback::CORRECT:
      drawGlow(target, intensity);
      break;
   case Feedback::INCORRECT:
      drawGhost(target, intensity);
      break;
   case Feedback::NONE:
      break;
   }
}

void Staff::draw(sf::RenderTarget& target, sf::RenderStates /*states*/) const
{
   target.draw(m_set_name);
   target.draw(m_hint);
   target.draw(m_hint_secondary);
   target.draw(m_cleff);
   target.draw(m_lines);
   if (m_display_note)
   {
      drawLedgerLines(target, m_staff_position);
      drawFeedback(target, feedbackIntensity());
      target.draw(m_note);
      target.draw(m_modifier);
   }
}
