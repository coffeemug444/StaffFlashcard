#pragma once

#include "game/practiceSession.hpp"
#include "ui/animation.hpp"

#include <SFML/Graphics.hpp>

// A ring around the notes that fills while they are being recognised, and
// bursts when they are accepted.
class LockOnRing
{
public:
   void update(const PracticeSession& session, float elapsed_seconds, ui::TimePoint now);
   void draw(sf::RenderTarget& target, sf::Color glow, ui::TimePoint now) const;

private:
   struct Circle
   {
      sf::Vector2f center;
      float radius{0.f};
   };

   int m_target_number{0};
   Circle m_circle;
   float m_shown_progress{0.f};
   Circle m_burst;
   ui::TimePoint m_burst_time;
};
