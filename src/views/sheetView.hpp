#pragma once

#include "game/practiceSession.hpp"

#include <SFML/Graphics.hpp>

// Draws a piece that is followed as a sheet: lines of a small staff with the
// notes as they are written, a marker on the step that the player is at, and
// above them a bar that shows how far through the piece that is.
class SheetView
{
public:
   // Call this once per frame while a piece is followed: the sheet moves up
   // smoothly as the player gets to its next line.
   void update(const PracticeSession& session, PracticeSession::TimePoint now);

   // The arrival runs from 0 to 1 while the marker moves to a new step.
   void draw(sf::RenderTarget& target, const PracticeSession& session, float arrival) const;

private:
   // The line of the sheet that is at the top, and when it was last moved.
   float m_top{0.f};
   PracticeSession::TimePoint m_time{};
};
