#pragma once

#include "game/practiceSession.hpp"

#include <SFML/Graphics.hpp>

#include <optional>
#include <span>
#include <string_view>
#include <vector>

// Draws a practice session on a treble staff.
class StaffView
{
public:
   StaffView();

   // The view size the exercise needs; freeplay leaves room for a key signature.
   static sf::Vector2f sizeFor(const Exercise& exercise);

   void draw(
      sf::RenderTarget& target,
      const PracticeSession& session,
      PracticeSession::TimePoint now) const;

private:
   static void drawTexts(
      sf::RenderTarget& target,
      const PracticeSession& session,
      float center_x);
   void drawStaff(sf::RenderTarget& target, const Exercise& exercise) const;
   void drawKeySignature(sf::RenderTarget& target, const KeySignature& key_signature) const;
   static void drawLedgerLines(
      sf::RenderTarget& target,
      std::span<const SpelledNote> notes,
      float x_offset);
   void drawNotes(
      sf::RenderTarget& target,
      std::span<const SpelledNote> notes,
      sf::Color color,
      float x_offset) const;
   void drawGlow(
      sf::RenderTarget& target,
      const std::vector<NoteOctave>& notes,
      float intensity,
      float x_offset) const;
   void drawGhosts(
      sf::RenderTarget& target,
      std::span<const SpelledNote> notes,
      float intensity,
      sf::Vector2f view_size) const;

   sf::Text m_note;
   sf::Text m_accidental;
   mutable sf::RenderTexture m_ghost_texture;
};
