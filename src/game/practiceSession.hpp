#pragma once

#include "game/exercise.hpp"
#include "game/practiceHistory.hpp"
#include "game/sessionSummary.hpp"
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

   // Only sprints have a countdown and an end.
   enum class Phase
   {
      COUNTDOWN,
      PLAYING,
      FINISHED
   };

   // The history must outlive the session.
   PracticeSession(std::mt19937::result_type seed, PracticeHistory& history);

   void start(Exercise exercise, TimePoint now, PracticeOptions options = {});

   // Returns true if a new target was chosen. Detections that were made for
   // the previous target must then be discarded.
   bool handleDetection(std::span<const NoteOctave> detected, TimePoint now);
   // Counts as playing the shown notes correctly, but the answer is not
   // recorded.
   bool cheat(TimePoint now);

   Phase phase(TimePoint now) const;
   bool isSprint() const { return m_sprint_start.has_value(); }
   float secondsUntilStart(TimePoint now) const;
   float secondsLeft(TimePoint now) const;

   // Gives up on the target, which counts as missed, and chooses another.
   void skip(TimePoint now);

   // Counts the targets since the start, from 1.
   int targetNumber() const { return m_target_number; }
   // Whether the previous target was skipped.
   bool wasSkipped() const { return m_skipped; }
   // How close the target is to being accepted, from 0 to 1.
   float lockOnProgress() const;
   // Targets answered in a row without skipping, needing the places to be
   // revealed or, for single notes, holding a wrong note.
   int streak() const { return m_streak; }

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

   // What was answered since the start; also recorded in the history.
   const std::vector<Answer>& answers() const { return m_answers; }

   // How many of them were not skipped.
   int score() const;

   Feedback feedback() const { return m_feedback; }
   // Fades from 1 to 0 after the last detection.
   float feedbackIntensity(TimePoint now) const;
   // After an incorrect detection: target notes that were heard, and, for
   // single-note practice only, the wrong notes.
   const std::vector<NoteOctave>& matchedNotes() const { return m_matched_notes; }
   const std::vector<SpelledNote>& ghostNotes() const { return m_ghost_notes; }

private:
   void recordAnswer(float seconds, bool skipped);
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
   // Prefers slow items if smart practice is on.
   std::discrete_distribution<std::size_t> distributionOver(
      std::span<const std::string> items) const;

   std::mt19937 m_random;
   PracticeHistory& m_history;
   PracticeOptions m_options;
   std::optional<TimePoint> m_sprint_start; // the end of the countdown

   Exercise m_exercise;
   std::string m_title;
   std::string m_detail;
   std::vector<SpelledNote> m_notes;
   std::vector<FretPlace> m_places;
   std::string m_item; // the target's name in the history
   bool m_cheated{false};
   std::vector<Answer> m_answers;
   TimePoint m_target_time;

   // Most recent first.
   std::deque<NoteOctave> m_recent_notes;
   std::deque<Chord> m_recent_chords;

   TimePoint m_accept_guesses_from;
   int m_correct_guesses{0};

   int m_target_number{0};
   bool m_skipped{false};
   int m_streak{0};
   int m_wrong_guesses{0}; // in a row
   std::vector<int> m_previous_pitches; // the last target, which may still ring

   Feedback m_feedback{Feedback::NONE};
   TimePoint m_feedback_time;
   std::vector<NoteOctave> m_matched_notes;
   std::vector<SpelledNote> m_ghost_notes;
};
