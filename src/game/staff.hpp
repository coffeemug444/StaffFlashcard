#pragma once

#include "music/types.hpp"

#include <SFML/Graphics.hpp>
#include <SFML/System/Clock.hpp>

#include <cstdint>
#include <vector>

class Staff : public sf::Drawable
{
public:
   explicit Staff(float height);

   void setNotes(const std::vector<NoteSet>& note_sets);

   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

   void guessNote(int tone_index);
   void cheat();

private:
   void drawCurrentNote();
   void drawLedgerLines(sf::RenderTarget& target) const;

   void setRandomNote();

   std::vector<NoteSet> m_note_sets;

   NoteOctave m_current_note;
   int m_staff_position{0};

   float m_height;
   float m_y1;
   float m_note_height;

   sf::Text m_set_name;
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

   sf::Clock m_clock;
   int32_t m_timeout{0};

   int m_correct_sequential_guesses{0};
};
