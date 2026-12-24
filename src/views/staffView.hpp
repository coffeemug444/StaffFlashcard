#pragma once

#include "game/practiceSession.hpp"
#include "views/sheetView.hpp"

#include <SFML/Graphics.hpp>

#include <span>
#include <vector>

// Draws a practice session: the notes to play on a treble staff, or a piece
// as a sheet, with the texts around them and the places to play.
class StaffView
{
public:
   // How to draw the notes of a new target while they arrive. A single target
   // uses the transform and the opacity; a queue of notes slides along the
   // staff with the arrival, which runs from 0 to 1, and so does the marker
   // on a sheet.
   struct Style
   {
      sf::Transform transform{};
      float opacity{1.f};
      float arrival{1.f};
   };

   StaffView();

   // Call this once per frame, before drawing.
   void update(const PracticeSession& session, PracticeSession::TimePoint now);

   void draw(
      sf::RenderTarget& target,
      const PracticeSession& session,
      const Style& style,
      PracticeSession::TimePoint now) const;

private:
   static void drawTexts(sf::RenderTarget& target, const PracticeSession& session);
   static void drawSprint(
      sf::RenderTarget& target,
      const PracticeSession& session,
      PracticeSession::TimePoint now);
   static void drawReveal(
      sf::RenderTarget& target,
      const PracticeSession& session,
      PracticeSession::TimePoint now);
   static void drawStaff(sf::RenderTarget& target, const Exercise& exercise);
   // The notes after the current one, dimmed, and the name of the set that
   // each is from if there are several.
   static void drawUpcoming(
      sf::RenderTarget& target,
      const PracticeSession& session,
      float arrival);
   void drawCurrent(
      sf::RenderTarget& target,
      const PracticeSession& session,
      const Style& style,
      PracticeSession::TimePoint now) const;
   void drawGlow(
      sf::RenderTarget& target,
      const std::vector<NoteOctave>& notes,
      const Style& style,
      float intensity) const;
   void drawGhosts(
      sf::RenderTarget& target,
      std::span<const SpelledNote> notes,
      float intensity) const;

   SheetView m_sheet;
   sf::Texture m_glow_texture; // white, tinted when drawn
   mutable sf::RenderTexture m_ghost_texture; // made anew for every drawing
};
