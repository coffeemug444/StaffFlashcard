#pragma once

#include "music/types.hpp"

#include <SFML/Graphics.hpp>
#include <SFML/System/Clock.hpp>

#include <cstdint>
#include <vector>

class Staff : public sf::Drawable
{
public:
   Staff(sf::Vector2f view_size, float staff_height);

   void setNotes(const std::vector<NoteSet>& note_sets);

   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

   void guessNote(int tone_index);
   void cheat();

private:
   enum class Feedback
   {
      NONE,
      CORRECT,
      INCORRECT
   };

   void drawCurrentNote();
   void drawLedgerLines(
      sf::RenderTarget& target,
      int staff_position,
      std::uint8_t alpha = 255) const;
   void drawFeedback(sf::RenderTarget& target, float intensity) const;
   void drawGlow(sf::RenderTarget& target, float intensity) const;
   void drawGhost(sf::RenderTarget& target, float intensity) const;
   float feedbackIntensity() const;

   void setCorrectFeedback();
   void setIncorrectFeedback(int tone_index);
   void setRandomNote();

   std::vector<NoteSet> m_note_sets;

   NoteOctave m_current_note{Note::A, -1};
   int m_staff_position{0};

   sf::Vector2f m_view_size;
   float m_height;
   float m_y1;
   float m_note_height;

   sf::Text m_set_name;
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

   bool m_display_note{false};

   Feedback m_feedback{Feedback::NONE};
   int m_ghost_tone_index{0};
   int m_ghost_staff_position{0};

   sf::Clock m_clock;
   sf::Clock m_feedback_clock;
   int32_t m_timeout{0};

   int m_correct_sequential_guesses{0};
};
