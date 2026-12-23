#pragma once

#include "music/types.hpp"

#include <SFML/Graphics.hpp>
#include <SFML/System/Clock.hpp>

#include <cstdint>
#include <mutex>
#include <optional>
#include <vector>

class Staff : public sf::Drawable
{
public:
   Staff(sf::Vector2f view_size, float staff_height);

   void setViewSize(sf::Vector2f view_size);
   void setNotes(const std::vector<NoteSet>& note_sets);

   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

   // Called from the audio thread; detections are queued and applied on the
   // main thread in update() so UI/font state is never touched cross-thread.
   void queueDetection(const std::vector<NoteOctave>& detected_notes);
   void update();
   void cheat();
   std::vector<NoteOctave> targetNotes() const;

private:
   enum class Feedback
   {
      NONE,
      CORRECT,
      INCORRECT
   };

   void drawCurrentNotes();
   void drawKeySignature(sf::RenderTarget& target) const;
   void drawLedgerLines(
      sf::RenderTarget& target,
      int min_staff_position,
      int max_staff_position,
      std::uint8_t alpha = 255,
      float x_offset = 0.f) const;
   void drawFeedback(sf::RenderTarget& target, float intensity) const;
   void drawGlow(
      sf::RenderTarget& target,
      const std::vector<NoteOctave>& notes,
      float intensity) const;
   void drawGhost(sf::RenderTarget& target, float intensity) const;
   void drawNote(
      sf::RenderTarget& target,
      NoteOctave note,
      sf::Color color,
      float x_offset,
      std::optional<NoteModifier> accidental) const;
   float freeplayNoteOffset() const;
   sf::Vector2f notePosition(NoteOctave note, float x_offset) const;
   std::vector<float> noteOffsets(const std::vector<NoteOctave>& notes) const;
   float feedbackIntensity() const;

   void setCorrectFeedback();
   void setIncorrectFeedback(const std::vector<NoteOctave>& detected_notes);
   void setFreeplayNote(const std::vector<NoteOctave>& detected_notes);
   void setRandomNote();
   void guessNotes(const std::vector<NoteOctave>& detected_notes);

   std::vector<NoteSet> m_note_sets;

   mutable std::mutex m_mutex;
   std::vector<std::vector<NoteOctave>> m_pending_detections;

   std::vector<NoteOctave> m_current_notes;
   std::vector<NoteOctave> m_matched_notes;
   std::vector<NoteOctave> m_ghost_notes;

   sf::Vector2f m_view_size;
   float m_height;
   float m_y1;
   float m_note_height;

   sf::Text m_set_name;
   sf::Text m_set_detail;
   sf::Text m_hint;
   sf::Text m_hint_secondary;
   sf::Text m_cleff;
   sf::Text m_lines;
   sf::Text m_extended_down_1_staff;
   sf::Text m_extended_down_2_staff;
   sf::Text m_extended_down_3_staff;
   sf::Text m_extended_up_1_staff;
   sf::Text m_extended_up_2_staff;
   sf::Text m_extended_up_3_staff;
   sf::Text m_note;
   sf::Text m_modifier;

   mutable sf::RenderTexture m_ghost_texture;

   bool m_freeplay{false};
   std::optional<KeySignature> m_key_signature;
   std::optional<NoteModifier> m_freeplay_accidental;
   bool m_display_note{false};

   Feedback m_feedback{Feedback::NONE};

   sf::Clock m_clock;
   sf::Clock m_feedback_clock;
   int32_t m_timeout{0};

   int m_correct_sequential_guesses{0};
};
