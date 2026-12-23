#pragma once

#include "game/practiceSession.hpp"
#include "ui/animation.hpp"

#include <SFML/Graphics.hpp>

#include <vector>

// Answered notes pop and fly off, skipped ones drop, and the next ones glide
// in.
class ReactingNotes
{
public:
   void update(const PracticeSession& session, ui::TimePoint now);

   // How to draw the current notes while they arrive.
   sf::Transform arrivalTransform(ui::TimePoint now) const;
   float arrivalOpacity(ui::TimePoint now) const;

   void drawDeparture(sf::RenderTarget& target, sf::Color glow, ui::TimePoint now) const;

private:
   float arrival(ui::TimePoint now) const;

   int m_target_number{0};
   std::vector<SpelledNote> m_notes;
   std::vector<SpelledNote> m_departing;
   bool m_skipped{false};
   ui::TimePoint m_change_time;
};
