#pragma once

#include "game/practiceSession.hpp"

#include <SFML/Graphics.hpp>

#include <span>
#include <vector>

// Draws a practice session on a treble staff.
class StaffView
{
public:
   StaffView();

   void draw(
      sf::RenderTarget& target,
      const PracticeSession& session,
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
   static void drawLedgerLines(
      sf::RenderTarget& target,
      std::span<const SpelledNote> notes,
      sf::Color color);
   static void drawNotes(
      sf::RenderTarget& target,
      std::span<const SpelledNote> notes,
      sf::Color color);
   void drawGlow(
      sf::RenderTarget& target,
      const std::vector<NoteOctave>& notes,
      float intensity) const;
   void drawGhosts(
      sf::RenderTarget& target,
      std::span<const SpelledNote> notes,
      float intensity) const;

   sf::Texture m_glow_texture; // white, tinted when drawn
   mutable sf::RenderTexture m_ghost_texture;
};
