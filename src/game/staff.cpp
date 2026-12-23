#include "staff.hpp"

#include "bs_assert.hpp"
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
constexpr float FEEDBACK_HOLD_MILLISECONDS = 120.f;
constexpr float FEEDBACK_FADE_MILLISECONDS = 220.f;
constexpr std::uint8_t GHOST_NOTE_ALPHA = 90;
constexpr float KEY_SIGNATURE_START_X = 106.f;
constexpr float KEY_SIGNATURE_SPACING = 22.f;
constexpr float FREEPLAY_NOTE_BASE_OFFSET = 30.f;

} // namespace

Staff::Staff(sf::Vector2f view_size, float staff_height)
   : m_view_size{view_size}
   , m_height{staff_height}
   , m_y1{m_height * 0.05f}
   , m_note_height{m_height * 0.167f}
   , m_set_name{ui::makeText("", 20, sf::Color{125, 205, 255}, true)}
   , m_set_detail{ui::makeText("", 12, theme::TEXT_MUTED)}
   , m_hint{ui::makeText(
        "Play the note shown on the staff", 12, theme::TEXT_MUTED)}
   , m_hint_secondary{ui::makeText(
        "Backspace: change setup", 12, theme::TEXT_MUTED)}
   , m_cleff{ui::font(), sf::String{glyphs::CLEF}, static_cast<unsigned>(staff_height)}
   , m_lines{ui::font(), sf::String{std::u32string(2, glyphs::STAFF)}, static_cast<unsigned>(staff_height)}
   , m_extended_down_1_staff{
        ui::font(), sf::String{glyphs::STAFF_SINGLE}, static_cast<unsigned>(staff_height)}
   , m_extended_down_2_staff{
        ui::font(), sf::String{glyphs::STAFF_DOUBLE}, static_cast<unsigned>(staff_height)}
   , m_extended_down_3_staff{
        ui::font(), sf::String{glyphs::STAFF_TRIPLE}, static_cast<unsigned>(staff_height)}
   , m_extended_up_1_staff{
        ui::font(), sf::String{glyphs::STAFF_SINGLE}, static_cast<unsigned>(staff_height)}
   , m_extended_up_2_staff{
        ui::font(), sf::String{glyphs::STAFF_DOUBLE}, static_cast<unsigned>(staff_height)}
   , m_extended_up_3_staff{
        ui::font(), sf::String{glyphs::STAFF_TRIPLE}, static_cast<unsigned>(staff_height)}
   , m_note{ui::font(), sf::String{' '} + sf::String{glyphs::WHOLE_NOTE}, static_cast<unsigned>(staff_height)}
   , m_modifier{ui::font(), sf::String{' '}, static_cast<unsigned>(staff_height * 0.8f)}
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

void Staff::setViewSize(sf::Vector2f view_size)
{
   m_view_size = view_size;
   const std::size_t staff_glyphs = view_size.x > 280.f ? 3 : 2;
   m_lines.setString(sf::String{std::u32string(staff_glyphs, glyphs::STAFF)});

   const float center_x = m_view_size.x / 2.f;
   ui::placeCentered(m_hint, center_x, 466.f);
   ui::placeCentered(m_hint_secondary, center_x, 484.f);
}

void Staff::setNotes(const std::vector<NoteSet>& note_sets)
{
   m_note_sets = note_sets;
   m_freeplay = not m_note_sets.empty() and m_note_sets.front().freeplay;
   if (m_freeplay)
   {
      m_key_signature = m_note_sets.front().key_signature;
      m_freeplay_accidental.reset();
      m_ghost_notes.clear();
      m_matched_notes.clear();
      {
         std::lock_guard lock{m_mutex};
         m_current_notes.clear();
      }
      m_feedback = Feedback::NONE;
      m_display_note = false;
      m_correct_sequential_guesses = 0;
      m_set_name.setString(m_note_sets.front().name);
      ui::placeCentered(m_set_name, m_view_size.x / 2.f, 10.f);
      m_set_detail.setString(m_note_sets.front().detail);
      ui::placeCentered(m_set_detail, m_view_size.x / 2.f, 32.f);
      m_hint.setString("Play any note to see it on the staff");
      ui::placeCentered(m_hint, m_view_size.x / 2.f, 466.f);
      return;
   }

   m_key_signature.reset();
   m_freeplay_accidental.reset();
   const bool has_chords =
      not m_note_sets.empty() and not m_note_sets.front().chords.empty();
   m_hint.setString(
      has_chords ? "Play the chord shown on the staff"
                 : "Play the note shown on the staff");
   ui::placeCentered(m_hint, m_view_size.x / 2.f, 466.f);
   setRandomNote();
}

void Staff::drawCurrentNotes()
{
   for (const NoteOctave& note : m_current_notes)
   {
      const int staff_position = mapNoteToStaffIndex(note);
      bs_assert(staff_position >= 0 and staff_position <= MAX_STAFF_POSITION);
   }
   m_display_note = true;
}

void Staff::setRandomNote()
{
   m_timeout = m_clock.getElapsedTime().asMilliseconds() + TIMEOUT_MILLISECONDS;

   static std::random_device rd;
   static std::mt19937 gen(rd());

   std::uniform_int_distribution<std::size_t> note_set_distr(0, m_note_sets.size() - 1);
   static std::vector<NoteOctave> prev_notes(3, NoteOctave{.note=Note::A, .octave=-1});
   static std::vector<Chord> prev_chords(3);

   const NoteOctave last_note =
      m_current_notes.size() == 1 ? m_current_notes.front() : NoteOctave{.note=Note::A, .octave=-1};
   int chord_attempts = 0;
   while (true)
   {
      const NoteSet& note_set = m_note_sets.at(note_set_distr(gen));
      m_set_name.setString(note_set.name);
      ui::placeCentered(m_set_name, m_view_size.x / 2.f, 10.f);
      m_set_detail.setString(note_set.detail);
      ui::placeCentered(m_set_detail, m_view_size.x / 2.f, 32.f);

      if (not note_set.chords.empty())
      {
         std::uniform_int_distribution<std::size_t> chord_distr(
            0,
            note_set.chords.size() - 1);
         const Chord& chord = note_set.chords.at(chord_distr(gen));
         if (chord_attempts++ < 50 and std::ranges::contains(prev_chords, chord))
         {
            continue; // too recent, unless this selection only has one chord
         }
         {
            std::lock_guard lock{m_mutex};
            m_current_notes = chord;
         }
         std::ranges::rotate(prev_chords, std::prev(prev_chords.end()));
         prev_chords.front() = chord;
         break;
      }

      std::uniform_int_distribution<std::size_t> note_distr(0, note_set.notes.size() - 1);
      const NoteOctave current_note = note_set.notes.at(note_distr(gen));
      {
         std::lock_guard lock{m_mutex};
         m_current_notes = {current_note};
      }

      if (mapNoteToStaffIndex(current_note) > MAX_STAFF_POSITION)
      {
         continue; // off the staff
      }
      if (std::ranges::contains(prev_notes, current_note))
      {
         continue; // too recent
      }
      if (toneIndex(current_note.note) == toneIndex(last_note.note))
      {
         continue;
      }

      const std::optional<int> position = fretPositionFromName(note_set.name);
      if (position.has_value())
      {
         const std::optional<int> last_fret = fretOfNote(last_note, *position);
         const std::optional<int> current_fret = fretOfNote(current_note, *position);
         if (last_fret == current_fret)
         {
            continue; // don't have two notes on the same fret in a row
         }
      }

      std::ranges::rotate(prev_notes, std::prev(prev_notes.end()));
      prev_notes.front() = current_note;
      break;
   }

   drawCurrentNotes();
   m_feedback = Feedback::NONE;
}

void Staff::setCorrectFeedback()
{
   m_feedback = Feedback::CORRECT;
   m_feedback_clock.restart();
}

void Staff::setFreeplayNote(const std::vector<NoteOctave>& detected_notes)
{
   if (detected_notes.empty())
   {
      return;
   }

   const auto highest = std::ranges::max_element(
      detected_notes,
      [](const NoteOctave& left, const NoteOctave& right) {
         return noteOctaveIndex(left) < noteOctaveIndex(right);
      });
   const NoteOctave detected = *highest;
   NoteOctave displayed = detected;
   if (m_key_signature.has_value())
   {
      const SpelledNote spelled = spellNoteInKey(detected, *m_key_signature);
      displayed = spelled.note;
      m_freeplay_accidental = spelled.accidental;
   }
   else
   {
      const NoteModifier modifier = getModifier(detected.note);
      m_freeplay_accidental =
         modifier == NoteModifier::NATURAL ? std::nullopt : std::optional{modifier};
   }

   {
      std::lock_guard lock{m_mutex};
      m_current_notes = {displayed};
   }
   m_ghost_notes.clear();
   m_matched_notes.clear();
   m_display_note = true;
   setCorrectFeedback();
}

void Staff::setIncorrectFeedback(const std::vector<NoteOctave>& detected_notes)
{
   m_matched_notes.clear();
   m_ghost_notes.clear();

   std::vector<int> target_indices;
   for (const NoteOctave& note : m_current_notes)
   {
      target_indices.push_back(noteOctaveIndex(note));
   }

   for (const NoteOctave& detected : detected_notes)
   {
      const int detected_index = noteOctaveIndex(detected);
      const auto match = std::ranges::find(target_indices, detected_index);
      if (match != target_indices.end())
      {
         const std::size_t position =
            static_cast<std::size_t>(std::distance(target_indices.begin(), match));
         if (not std::ranges::contains(m_matched_notes, m_current_notes.at(position)))
         {
            m_matched_notes.push_back(m_current_notes.at(position));
         }
      }
      else if (m_current_notes.size() == 1)
      {
         // Ghost notes are useful for single-note practice, but in chord mode
         // matching notes glow instead and wrong notes are simply not shown.
         m_ghost_notes.push_back(detected);
      }
   }

   m_feedback = Feedback::INCORRECT;
   m_feedback_clock.restart();
}

void Staff::guessNotes(const std::vector<NoteOctave>& detected_notes)
{
   if (m_freeplay)
   {
      return;
   }

   std::vector<int> target_indices;
   for (const NoteOctave& note : m_current_notes)
   {
      target_indices.push_back(noteOctaveIndex(note));
   }
   std::vector<int> detected_indices;
   for (const NoteOctave& note : detected_notes)
   {
      detected_indices.push_back(noteOctaveIndex(note));
   }
   std::ranges::sort(target_indices);
   std::ranges::sort(detected_indices);
   target_indices.erase(
      std::unique(target_indices.begin(), target_indices.end()),
      target_indices.end());
   detected_indices.erase(
      std::unique(detected_indices.begin(), detected_indices.end()),
      detected_indices.end());

   const bool correct = target_indices == detected_indices;
   if (correct)
   {
      setCorrectFeedback();
   }
   else
   {
      setIncorrectFeedback(detected_notes);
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

void Staff::queueDetection(const std::vector<NoteOctave>& detected_notes)
{
   std::lock_guard lock{m_mutex};
   m_pending_detections.push_back(detected_notes);
}

void Staff::update()
{
   std::vector<std::vector<NoteOctave>> pending;
   {
      std::lock_guard lock{m_mutex};
      pending.swap(m_pending_detections);
   }
   for (const std::vector<NoteOctave>& detected_notes : pending)
   {
      if (m_freeplay)
      {
         setFreeplayNote(detected_notes);
      }
      else
      {
         guessNotes(detected_notes);
      }
   }
}

void Staff::cheat()
{
   if (not m_freeplay)
   {
      guessNotes(m_current_notes);
   }
}

std::vector<NoteOctave> Staff::targetNotes() const
{
   std::lock_guard lock{m_mutex};
   return m_current_notes;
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

std::vector<float> Staff::noteOffsets(const std::vector<NoteOctave>& notes) const
{
   std::vector<float> offsets(notes.size(), 0.f);
   std::vector<std::size_t> order(notes.size());
   for (std::size_t i = 0; i < order.size(); ++i)
   {
      order.at(i) = i;
   }
   std::ranges::sort(order, [&](std::size_t left, std::size_t right) {
      return mapNoteToStaffIndex(notes.at(left)) < mapNoteToStaffIndex(notes.at(right));
   });

   // Offset adjacent staff positions (seconds) so whole-note heads do not
   // overlap, which can happen in inverted seventh chords and wide voicings.
   for (std::size_t i = 1; i < order.size(); ++i)
   {
      const std::size_t previous = order.at(i - 1);
      const std::size_t current = order.at(i);
      const int distance =
         mapNoteToStaffIndex(notes.at(current))
         - mapNoteToStaffIndex(notes.at(previous));
      if (distance <= 1 and offsets.at(previous) == 0.f)
      {
         offsets.at(current) = m_height * 0.18f;
      }
   }
   return offsets;
}

float Staff::freeplayNoteOffset() const
{
   if (not m_freeplay)
   {
      return 0.f;
   }
   const std::size_t key_sig_count =
      m_key_signature.has_value() ? m_key_signature->positions.size() : 0;
   return FREEPLAY_NOTE_BASE_OFFSET
      + (static_cast<float>(key_sig_count) * KEY_SIGNATURE_SPACING);
}

sf::Vector2f Staff::notePosition(NoteOctave note, float x_offset) const
{
   const int staff_position = mapNoteToStaffIndex(note);
   return {
      (m_height * 0.4f) + x_offset,
      HEIGHT_OFFSET + m_y1 - ((staff_position * m_note_height) / 2.f)
         + (m_height * 0.8f),
   };
}

void Staff::drawNote(
   sf::RenderTarget& target,
   NoteOctave note,
   sf::Color color,
   float x_offset,
   std::optional<NoteModifier> accidental) const
{
   const sf::Vector2f position = notePosition(note, x_offset);
   sf::Text glyph = m_note;
   glyph.setPosition(position);
   glyph.setFillColor(color);
   target.draw(glyph);

   if (not accidental.has_value())
   {
      return;
   }

   switch (*accidental)
   {
   case NoteModifier::FLAT:
   {
      sf::Text modifier = m_modifier;
      modifier.setString(sf::String{glyphs::FLAT});
      modifier.setPosition({
         position.x + (m_height * 0.15f),
         position.y + (m_height * 0.32f),
      });
      modifier.setFillColor(color);
      target.draw(modifier);
      break;
   }
   case NoteModifier::SHARP:
   {
      sf::Text modifier = m_modifier;
      modifier.setString(sf::String{glyphs::SHARP});
      modifier.setPosition({
         position.x + (m_height * 0.15f),
         position.y + (m_height * 0.32f),
      });
      modifier.setFillColor(color);
      target.draw(modifier);
      break;
   }
   case NoteModifier::NATURAL:
   {
      sf::Text modifier = m_modifier;
      modifier.setString(sf::String{glyphs::NATURAL});
      modifier.setPosition({
         position.x + (m_height * 0.15f),
         position.y + (m_height * 0.32f),
      });
      modifier.setFillColor(color);
      target.draw(modifier);
      break;
   }
   }
}

void Staff::drawGlow(
   sf::RenderTarget& target,
   const std::vector<NoteOctave>& notes,
   float intensity) const
{
   struct GlowPass
   {
      float thickness;
      std::uint8_t alpha;
   };
   constexpr std::array<GlowPass, 3> GLOW_PASSES = {{
      {12.f, 24},
      {7.f, 42},
      {3.f, 76},
   }};

   const float base_offset = freeplayNoteOffset();
   const std::vector<float> offsets = noteOffsets(notes);
   for (std::size_t i = 0; i < notes.size(); ++i)
   {
      const NoteOctave& note = notes.at(i);
      sf::Text glow = m_note;
      glow.setPosition(notePosition(note, offsets.at(i) + base_offset));
      glow.setFillColor(sf::Color::Transparent);
      for (const GlowPass& pass : GLOW_PASSES)
      {
         glow.setOutlineThickness(pass.thickness);
         glow.setOutlineColor(sf::Color{
            165,
            255,
            160,
            static_cast<std::uint8_t>(static_cast<float>(pass.alpha) * intensity),
         });
         target.draw(glow);
      }
   }
}

void Staff::drawGhost(sf::RenderTarget& target, float intensity) const
{
   if (m_ghost_notes.empty())
   {
      return;
   }

   const auto ghost_alpha =
      static_cast<std::uint8_t>(static_cast<float>(GHOST_NOTE_ALPHA) * intensity);

   const sf::Vector2u texture_size{
      static_cast<unsigned>(m_view_size.x),
      static_cast<unsigned>(m_view_size.y),
   };
   if (m_ghost_texture.getSize() != texture_size)
   {
      const bool resized = m_ghost_texture.resize(texture_size);
      bs_assert(resized);
   }
   m_ghost_texture.clear(sf::Color::Transparent);

   int min_position = mapNoteToStaffIndex(m_ghost_notes.front());
   int max_position = min_position;
   for (const NoteOctave& note : m_ghost_notes)
   {
      const int position = mapNoteToStaffIndex(note);
      min_position = std::min(min_position, position);
      max_position = std::max(max_position, position);
   }
   if (max_position >= 0 and min_position <= MAX_STAFF_POSITION)
   {
      drawLedgerLines(m_ghost_texture, min_position, max_position);
   }

   const sf::Color ghost_color{160, 195, 255};
   const std::vector<float> offsets = noteOffsets(m_ghost_notes);
   for (std::size_t i = 0; i < m_ghost_notes.size(); ++i)
   {
      const NoteOctave& ghost = m_ghost_notes.at(i);
      const NoteModifier modifier = getModifier(ghost.note);
      const std::optional<NoteModifier> accidental =
         modifier == NoteModifier::NATURAL ? std::nullopt : std::optional{modifier};
      drawNote(m_ghost_texture, ghost, ghost_color, offsets.at(i), accidental);
   }
   m_ghost_texture.display();

   // Composite the whole ghost layer once so overlapping glyphs do not
   // accumulate opacity; the ledger lines and notes fade as a single image.
   sf::Sprite ghost_sprite(m_ghost_texture.getTexture());
   ghost_sprite.setColor(sf::Color{255, 255, 255, ghost_alpha});
   target.draw(ghost_sprite);
}

void Staff::drawKeySignature(sf::RenderTarget& target) const
{
   if (not m_key_signature.has_value() or m_key_signature->positions.empty())
   {
      return;
   }

   const bool is_sharp = m_key_signature->accidental == NoteModifier::SHARP;
   const char32_t glyph = is_sharp ? glyphs::SHARP : glyphs::FLAT;
   const float y_adjust = m_height * 0.32f;
   const sf::Color key_color = m_lines.getFillColor();

   for (std::size_t i = 0; i < m_key_signature->positions.size(); ++i)
   {
      const NoteOctave& pos_note = m_key_signature->positions.at(i);
      sf::Text modifier = m_modifier;
      modifier.setString(sf::String{glyph});
      modifier.setFillColor(key_color);
      const float x = KEY_SIGNATURE_START_X
         + (static_cast<float>(i) * KEY_SIGNATURE_SPACING);
      const float y = notePosition(pos_note, 0.f).y + y_adjust;
      modifier.setPosition({x, y});
      target.draw(modifier);
   }
}

void Staff::drawLedgerLines(
   sf::RenderTarget& target,
   int min_staff_position,
   int max_staff_position,
   std::uint8_t alpha,
   float x_offset) const
{
   // Keep the original ledger-line visibility rules. For very low/high notes,
   // both a single and a triple ledger glyph are drawn at the shared position.
   const bool down_3 = min_staff_position <= 1;
   const bool down_2 = not down_3 and min_staff_position <= 3;
   const bool down_1 = not down_2 and min_staff_position <= 5;

   const bool up_3 = max_staff_position >= 21;
   const bool up_2 = not up_3 and max_staff_position >= 19;
   const bool up_1 = not up_2 and max_staff_position >= 17;

   const auto draw = [&](const sf::Text& ledger) {
      if (alpha == 255 and x_offset == 0.f)
      {
         target.draw(ledger);
         return;
      }
      sf::Text adjusted = ledger;
      if (x_offset != 0.f)
      {
         adjusted.move({x_offset, 0.f});
      }
      if (alpha != 255)
      {
         sf::Color color = adjusted.getFillColor();
         color.a = alpha;
         adjusted.setFillColor(color);
      }
      target.draw(adjusted);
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
      drawGlow(target, m_current_notes, intensity);
      break;
   case Feedback::INCORRECT:
      if (not m_matched_notes.empty())
      {
         drawGlow(target, m_matched_notes, intensity * 0.65f);
      }
      drawGhost(target, intensity);
      break;
   case Feedback::NONE:
      break;
   }
}

void Staff::draw(sf::RenderTarget& target, sf::RenderStates /*states*/) const
{
   target.draw(m_set_name);
   target.draw(m_set_detail);
   target.draw(m_hint);
   target.draw(m_hint_secondary);
   target.draw(m_cleff);
   target.draw(m_lines);
   if (m_freeplay)
   {
      drawKeySignature(target);
   }
   if (m_display_note and not m_current_notes.empty())
   {
      int min_position = mapNoteToStaffIndex(m_current_notes.front());
      int max_position = min_position;
      for (const NoteOctave& note : m_current_notes)
      {
         const int position = mapNoteToStaffIndex(note);
         min_position = std::min(min_position, position);
         max_position = std::max(max_position, position);
      }
      const float base_offset = freeplayNoteOffset();
      drawLedgerLines(target, min_position, max_position, 255, base_offset);
      drawFeedback(target, feedbackIntensity());
      const std::vector<float> offsets = noteOffsets(m_current_notes);
      for (std::size_t i = 0; i < m_current_notes.size(); ++i)
      {
         const NoteOctave& note = m_current_notes.at(i);
         std::optional<NoteModifier> accidental;
         if (m_freeplay)
         {
            accidental = m_freeplay_accidental;
         }
         else
         {
            const NoteModifier modifier = getModifier(note.note);
            if (modifier != NoteModifier::NATURAL)
            {
               accidental = modifier;
            }
         }
         drawNote(
            target,
            note,
            sf::Color{255, 215, 90},
            offsets.at(i) + base_offset,
            accidental);
      }
   }
}
