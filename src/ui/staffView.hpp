#pragma once

#include "game/practiceSession.hpp"

#include <SFML/Graphics.hpp>

#include <span>
#include <vector>

// Draws a practice session on a treble staff.
class StaffView
{
public:
   // How to draw the notes of a new target while they arrive. A single target
   // uses the transform and the opacity; a queue of notes slides along the
   // staff with the arrival, which runs from 0 to 1.
   struct Style
   {
      sf::Transform transform{};
      float opacity{1.f};
      float arrival{1.f};
   };

   StaffView();

   void draw(
      sf::RenderTarget& target,
      const PracticeSession& session,
      const Style& style,
      PracticeSession::TimePoint now) const;

   static void drawNotes(
      sf::RenderTarget& target,
      std::span<const SpelledNote> notes,
      sf::Color color,
      const sf::RenderStates& states = {},
      bool with_heads = true);
   // The center of the note heads.
   static sf::Vector2f centerOf(std::span<const SpelledNote> notes);

private:
   // A piece, as lines of a sheet with the place that the player is at.
   void drawSheet(
      sf::RenderTarget& target,
      const PracticeSession& session,
      float arrival,
      PracticeSession::TimePoint now) const;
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
   // The notes after the current one, dimmed, and where each is to be played
   // if the exercise has several strings or positions.
   static void drawUpcoming(
      sf::RenderTarget& target,
      const PracticeSession& session,
      float arrival);
   static void drawLedgerLines(
      sf::RenderTarget& target,
      std::span<const SpelledNote> notes,
      sf::Color color,
      const sf::RenderStates& states = {});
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

   sf::Texture m_glow_texture; // white, tinted when drawn
   mutable sf::RenderTexture m_ghost_texture;
   // The line of the sheet that is at the top, which follows the player, and
   // when it was last moved.
   mutable float m_sheet_top{0.f};
   mutable PracticeSession::TimePoint m_sheet_time{};
};
