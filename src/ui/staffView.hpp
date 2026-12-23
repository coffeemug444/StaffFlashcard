#pragma once

#include "game/practiceSession.hpp"

#include <SFML/Graphics.hpp>

#include <span>
#include <vector>

// Draws a practice session on a treble staff.
class StaffView
{
public:
   // How to draw the current notes.
   struct Style
   {
      sf::Color glow;
      sf::Transform transform{};
      float opacity{1.f};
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
      const sf::RenderStates& states = {});
   // The center of the note heads, and the distance between the outermost ones.
   static sf::Vector2f centerOf(std::span<const SpelledNote> notes);
   static float heightOf(std::span<const SpelledNote> notes);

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
      sf::Color color,
      const sf::RenderStates& states = {});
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
};
