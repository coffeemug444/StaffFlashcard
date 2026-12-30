#pragma once

#include "game/exercise.hpp"
#include "game/practiceHistory.hpp"
#include "game/sessionSummary.hpp"
#include "music/fingering.hpp"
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
#include <utility>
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

   // Only sprints have a countdown. Sprints and pieces have an end.
   enum class Phase
   {
      COUNTDOWN,
      PLAYING,
      FINISHED
   };

   // Something to play: one note or one chord. Freeplay has a single target
   // that shows the last note that was heard.
   struct Target
   {
      std::string title;
      std::string detail;
      std::vector<SpelledNote> notes;
      // Where the notes can be played within the exercise.
      std::vector<FretPlace> places;
      std::string item; // the target's name in the history
      // The fret position (1-based) or the string that is practised, if the
      // target was chosen from one. For an interval, the string of its root.
      std::optional<int> position{};
      std::optional<int> string{};
   };

   // The history must outlive the session.
   PracticeSession(std::mt19937::result_type seed, PracticeHistory& history);

   void start(Exercise exercise, TimePoint now, PracticeOptions options = {});

   // Returns true if a new target was chosen. Detections that were made for
   // the previous target must then be discarded.
   //
   // A piece is followed instead of tested: the detections are the notes that
   // were struck. Half of the notes of the current step, struck together, move
   // on to the next. Three steps in a row that are heard further on move on
   // to there, and the steps that were left out count as mistakes. Nothing
   // else moves.
   // louder: while following a piece, the notes that got louder, struck or
   // not.
   bool handleDetection(
      std::span<const NoteOctave> detected, TimePoint now, std::span<const NoteOctave> louder = {});
   // Counts as playing the shown notes correctly, but the answer is not
   // recorded. A piece moves on by one step.
   bool cheat(TimePoint now);

   // A note was struck. A target that repeats the previous one is waiting for
   // this, because the previous note may still be ringing.
   void handleAttack();
   Phase phase(TimePoint now) const;

   // Whether the exercise is a piece, which is followed.
   bool follows() const { return std::holds_alternative<Piece>(m_exercise); }
   bool isSprint() const { return m_sprint_start.has_value(); }
   float secondsUntilStart(TimePoint now) const;
   float secondsLeft(TimePoint now) const;

   // Counts the targets since the start, from 1.
   int targetNumber() const { return m_target_number; }

   // The notes the player has to play; empty in freeplay.
   std::vector<NoteOctave> target() const;

   const Exercise& exercise() const { return m_exercise; }
   const std::string& title() const { return current().title; }
   const std::string& detail() const { return current().detail; }
   const std::vector<SpelledNote>& notes() const { return current().notes; }

   // The current target, followed by the next ones of single notes or a piece.
   const std::deque<Target>& queue() const { return m_queue; }
   // Whether the next targets are shown too. The queue may still hold only
   // one, at the end of a piece.
   bool readsAhead() const;
   // Whether the last target of the queue joined it with the current target.
   bool queueGrew() const { return m_queue_grew; }

   // Where the shown notes can be played within the exercise.
   const std::vector<FretPlace>& places() const { return current().places; }
   // Whether the player has been stuck for long enough to be shown the places.
   bool isRevealed(TimePoint now) const { return revealSeconds(now) > 0.f; }
   // The time since the places were revealed.
   float revealSeconds(TimePoint now) const;

   // What was answered since the start; also recorded in the history.
   const std::vector<Answer>& answers() const { return m_answers; }

   Feedback feedback() const { return m_feedback; }
   // Fades from 1 to 0 after the last detection.
   float feedbackIntensity(TimePoint now) const;
   // After an incorrect detection: target notes that were heard, and, for
   // single-note practice only, the wrong notes.
   const std::vector<NoteOctave>& matchedNotes() const { return m_matched_notes; }
   const std::vector<SpelledNote>& ghostNotes() const { return m_ghost_notes; }

private:
   void recordAnswer(TimePoint now);
   void noteWrongDetection(std::span<const NoteOctave> detected);
   void chooseTarget(TimePoint now);
   Target chooseNote(const NotePractice& practice);
   Target chooseChord(const ChordPractice& practice);
   Target pieceTarget(const Piece& piece, std::size_t step) const;
   bool followPiece(std::span<const NoteOctave> struck, TimePoint now);
   // Leaves the current step of a piece. Returns false if it was the last.
   // Counts the pitches that belong to the current step. Returns true if
   // enough of it was struck.
   bool hearStep(std::span<const int> pitches, TimePoint now);
   bool findPlace(std::span<const int> pitches, TimePoint now);
   bool leaveStep(TimePoint now, bool missed);
   // Whether a wrong detection is shown, and can count as a mistake: only if
   // one note is asked for, as chords pass through partial matches.
   bool judgesWrongNotes() const;
   // The key signature the notes are written in, if any.
   const KeySignature* keySignature() const;
   const Target& current() const { return m_queue.front(); }
   Target& current() { return m_queue.front(); }
   bool isGoodNextNote(NoteOctave note, const NoteSet& set) const;
   void showFreeplayNote(
      const Freeplay& freeplay,
      std::span<const NoteOctave> detected,
      TimePoint now);
   // Whether this is the previous target, which often rings on after the next
   // one is shown. It counts as new again after a pause, another note or an
   // attack.
   bool isPreviousNoteRinging(std::span<const NoteOctave> detected, TimePoint now);
   void setFeedback(Feedback feedback, TimePoint now);
   void setIncorrectFeedback(std::span<const NoteOctave> detected, TimePoint now);
   std::size_t randomIndex(std::size_t size);
   // Prefers slow items.
   std::discrete_distribution<std::size_t> distributionOver(
      std::span<const std::string> items) const;

   std::mt19937 m_random;
   PracticeHistory& m_history;
   PracticeOptions m_options;
   std::optional<TimePoint> m_sprint_start; // the end of the countdown

   Exercise m_exercise;
   std::deque<Target> m_queue{Target{}}; // never empty; the front is current
   bool m_queue_grew{false};
   std::size_t m_next_step{0}; // of a piece: the first one not yet in the queue
   std::vector<std::vector<FretPlace>> m_fingering; // of a piece: where to play each step
   // While following: the pitches of the step that was played last.
   std::vector<int> m_left_pitches;
   // Whether a note of the next step was heard, and when.
   bool m_next_doubted{false};
   TimePoint m_doubt_time{};
   std::vector<int> m_doubt_pitches; // those notes
   // While following: the pitches of the current step that were struck, with
   // when that was.
   std::vector<std::pair<int, TimePoint>> m_struck_pitches;
   // And those that got louder, struck or not.
   std::vector<std::pair<int, TimePoint>> m_louder_pitches;
   // While following: how many steps in a row were heard up to a step that
   // is further on, and when the last of them was.
   struct Trail
   {
      std::size_t step;
      int length;
      TimePoint time;
   };
   std::vector<Trail> m_trails;
   bool m_piece_finished{false};
   bool m_cheated{false};
   // A wrong note counts as a mistake once it was clearly played.
   bool m_mistake{false};
   std::vector<int> m_wrong_pitches;
   int m_wrong_detections{0}; // of m_wrong_pitches, in a row
   std::vector<Answer> m_answers;
   TimePoint m_target_time;

   // The targets that were chosen last, most recent first.
   std::deque<NoteOctave> m_recent_notes;
   std::deque<Chord> m_recent_chords;

   TimePoint m_accept_guesses_from;
   int m_correct_guesses{0};

   int m_target_number{0};

   std::vector<int> m_ringing_pitches; // empty once the previous note has stopped
   TimePoint m_ringing_time; // when it was last heard
   int m_other_detections{0}; // in a row, since then

   Feedback m_feedback{Feedback::NONE};
   TimePoint m_feedback_time;
   std::vector<NoteOctave> m_matched_notes;
   std::vector<SpelledNote> m_ghost_notes;
};
