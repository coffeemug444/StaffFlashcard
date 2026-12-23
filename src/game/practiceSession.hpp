#pragma once

#include "game/exercise.hpp"
#include "music/fretboard.hpp"
#include "music/note.hpp"
#include "music/scales.hpp"

#include <chrono>
#include <cstdint>
#include <deque>
#include <optional>
#include <random>
#include <span>
#include <string>
#include <vector>

// The rules of a running exercise: what to show, and how to react to the notes
// that were heard. Drawing and audio live elsewhere; time and randomness are
// passed in.
class PracticeSession
{
public:
   using TimePoint = std::chrono::steady_clock::time_point;

   enum class Feedback
   {
      NONE,
      CORRECT,
      INCORRECT
   };

   explicit PracticeSession(std::mt19937::result_type seed);

   void start(Exercise exercise, TimePoint now);

   // Returns true if a new target was chosen. Detections that were made for
   // the previous target must then be discarded.
   bool handleDetection(std::span<const NoteOctave> detected, TimePoint now);
   // Counts as playing the shown notes correctly.
   bool cheat(TimePoint now);

   // The notes the player has to play; empty in freeplay.
   std::vector<NoteOctave> target() const;

   const Exercise& exercise() const { return m_exercise; }
   const std::string& title() const { return m_title; }
   const std::string& detail() const { return m_detail; }
   const std::vector<SpelledNote>& notes() const { return m_notes; }

   // Where the shown notes can be played within the exercise.
   const std::vector<FretPlace>& places() const { return m_places; }
   // Whether the player has been stuck for long enough to be shown the places.
   bool isRevealed(TimePoint now) const { return revealSeconds(now) > 0.f; }
   // The time since the places were revealed.
   float revealSeconds(TimePoint now) const;

   Feedback feedback() const { return m_feedback; }
   // Fades from 1 to 0 after the last detection.
   float feedbackIntensity(TimePoint now) const;
   // After an incorrect detection: target notes that were heard, and, for
   // single-note practice only, the wrong notes.
   const std::vector<NoteOctave>& matchedNotes() const { return m_matched_notes; }
   const std::vector<SpelledNote>& ghostNotes() const { return m_ghost_notes; }

private:
   void chooseTarget(TimePoint now);
   void chooseNote(const NotePractice& practice);
   void chooseChord(const ChordPractice& practice);
   bool isGoodNextNote(NoteOctave note, const NoteSet& set) const;
   void showFreeplayNote(
      const Freeplay& freeplay,
      std::span<const NoteOctave> detected,
      TimePoint now);
   void setFeedback(Feedback feedback, TimePoint now);
   void setIncorrectFeedback(std::span<const NoteOctave> detected, TimePoint now);
   std::size_t randomIndex(std::size_t size);

   std::mt19937 m_random;

   Exercise m_exercise;
   std::string m_title;
   std::string m_detail;
   std::vector<SpelledNote> m_notes;
   std::vector<FretPlace> m_places;
   TimePoint m_target_time;

   // Most recent first.
   std::deque<NoteOctave> m_recent_notes;
   std::deque<Chord> m_recent_chords;

   TimePoint m_accept_guesses_from;
   int m_correct_guesses{0};

   Feedback m_feedback{Feedback::NONE};
   TimePoint m_feedback_time;
   std::vector<NoteOctave> m_matched_notes;
   std::vector<SpelledNote> m_ghost_notes;
};
