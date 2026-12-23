#pragma once

#include "game/practiceSession.hpp"

#include <SFML/Graphics.hpp>

#include <span>
#include <vector>

// Draws a practice session on a treble staff.
class StaffView
{
public:
   void draw(
      sf::RenderTarget& target,
      const PracticeSession& session,
      PracticeSession::TimePoint now) const;

private:
   static void drawTexts(sf::RenderTarget& target, const PracticeSession& session);
   static void drawStaff(sf::RenderTarget& target, const Exercise& exercise);
   static void drawLedgerLines(
      sf::RenderTarget& target,
      std::span<const SpelledNote> notes,
      sf::Color color);
   static void drawNotes(
      sf::RenderTarget& target,
      std::span<const SpelledNote> notes,
      sf::Color color);
   static void drawGlow(
      sf::RenderTarget& target,
      const std::vector<NoteOctave>& notes,
      float intensity);
   void drawGhosts(
      sf::RenderTarget& target,
      std::span<const SpelledNote> notes,
      float intensity) const;

   mutable sf::RenderTexture m_ghost_texture;
};
