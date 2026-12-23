#include "practiceSession.hpp"

#include "bs_assert.hpp"

#include <algorithm>
#include <utility>

namespace
{

using namespace std::chrono_literals;
using Milliseconds = std::chrono::duration<float, std::milli>;

constexpr auto NEW_TARGET_TIMEOUT = 500ms;
constexpr int CORRECT_GUESSES_TO_ADVANCE = 3;
constexpr Milliseconds FEEDBACK_HOLD = 120ms;
constexpr Milliseconds FEEDBACK_FADE = 220ms;

constexpr std::chrono::duration<float> REVEAL_DELAY = 5s;

constexpr std::size_t RECENT_COUNT = 3;
// Small selections may not contain a target that satisfies every preference.
constexpr int MAX_CHOICE_ATTEMPTS = 500;

// One space above the highest ledger line can still be notated.
constexpr int MAX_FREEPLAY_POSITION = MAX_STAFF_POSITION + 1;

SpelledNote withOwnAccidental(NoteOctave note)
{
   const NoteModifier modifier = getModifier(note.note);
   return {
      .note = note,
      .accidental =
         modifier == NoteModifier::NATURAL ? std::nullopt : std::optional{modifier},
   };
}

std::vector<FretPlace> placesInSet(NoteOctave note, const NoteSet& set)
{
   std::vector<FretPlace> places = placesOfNote(note);
   std::erase_if(places, [&](FretPlace place) {
      return (set.string.has_value() and place.string != *set.string)
         or (set.position.has_value()
             and not std::ranges::contains(fretsInPosition(*set.position), place.fret));
   });
   return places;
}

template <typename T>
void remember(std::deque<T>& recent, const T& value)
{
   recent.push_front(value);
   if (recent.size() > RECENT_COUNT)
   {
      recent.pop_back();
   }
}

} // namespace

PracticeSession::PracticeSession(std::mt19937::result_type seed)
   : m_random{seed}
{
}

void PracticeSession::start(Exercise exercise, TimePoint now)
{
   m_exercise = std::move(exercise);
   m_notes.clear();
   m_places.clear();
   m_recent_notes.clear();
   m_recent_chords.clear();
   chooseTarget(now);
}

bool PracticeSession::handleDetection(std::span<const NoteOctave> detected, TimePoint now)
{
   if (const auto* freeplay = std::get_if<Freeplay>(&m_exercise))
   {
      showFreeplayNote(*freeplay, detected, now);
      return false;
   }

   const bool correct = pitchSet(detected) == pitchSet(target());
   if (correct)
   {
      setFeedback(Feedback::CORRECT, now);
   }
   else
   {
      setIncorrectFeedback(detected, now);
   }

   if (now < m_accept_guesses_from)
   {
      return false;
   }

   m_correct_guesses = correct ? m_correct_guesses + 1 : 0;
   if (m_correct_guesses < CORRECT_GUESSES_TO_ADVANCE)
   {
      return false;
   }
   chooseTarget(now);
   return true;
}

bool PracticeSession::cheat(TimePoint now)
{
   if (std::holds_alternative<Freeplay>(m_exercise))
   {
      return false;
   }
   return handleDetection(target(), now);
}

std::vector<NoteOctave> PracticeSession::target() const
{
   std::vector<NoteOctave> out;
   if (not std::holds_alternative<Freeplay>(m_exercise))
   {
      std::ranges::transform(m_notes, std::back_inserter(out), &SpelledNote::note);
   }
   return out;
}

float PracticeSession::feedbackIntensity(TimePoint now) const
{
   if (m_feedback == Feedback::NONE)
   {
      return 0.f;
   }
   const Milliseconds fading = Milliseconds{now - m_feedback_time} - FEEDBACK_HOLD;
   return std::clamp(1.f - (fading / FEEDBACK_FADE), 0.f, 1.f);
}

float PracticeSession::revealSeconds(TimePoint now) const
{
   if (m_places.empty())
   {
      return 0.f;
   }
   const std::chrono::duration<float> revealed = (now - m_target_time) - REVEAL_DELAY;
   return std::max(revealed.count(), 0.f);
}

void PracticeSession::chooseTarget(TimePoint now)
{
   if (const auto* notes = std::get_if<NotePractice>(&m_exercise))
   {
      chooseNote(*notes);
   }
   else if (const auto* chords = std::get_if<ChordPractice>(&m_exercise))
   {
      chooseChord(*chords);
   }
   else
   {
      m_title = std::get<Freeplay>(m_exercise).name;
      m_detail = "Freeplay";
   }

   m_target_time = now;
   m_accept_guesses_from = now + NEW_TARGET_TIMEOUT;
   m_correct_guesses = 0;
   m_feedback = Feedback::NONE;
   m_matched_notes.clear();
   m_ghost_notes.clear();
}

void PracticeSession::chooseNote(const NotePractice& practice)
{
   for (int attempt = 1;; ++attempt)
   {
      const NoteSet& set = practice.sets.at(randomIndex(practice.sets.size()));
      const NoteOctave note = set.notes.at(randomIndex(set.notes.size()));
      if (attempt < MAX_CHOICE_ATTEMPTS and not isGoodNextNote(note, set))
      {
         continue;
      }
      m_title = set.name;
      m_detail.clear();
      m_notes = {withOwnAccidental(note)};
      m_places = placesInSet(note, set);
      remember(m_recent_notes, note);
      return;
   }
}

void PracticeSession::chooseChord(const ChordPractice& practice)
{
   for (int attempt = 1;; ++attempt)
   {
      const ChordSet& set = practice.sets.at(randomIndex(practice.sets.size()));
      const Chord& chord = set.chords.at(randomIndex(set.chords.size()));
      if (attempt < MAX_CHOICE_ATTEMPTS and std::ranges::contains(m_recent_chords, chord))
      {
         continue;
      }
      m_title = set.name;
      m_detail = set.detail;
      m_notes.clear();
      std::ranges::transform(chord, std::back_inserter(m_notes), withOwnAccidental);
      m_places = fingeringOf(chord, set);
      remember(m_recent_chords, chord);
      return;
   }
}

bool PracticeSession::isGoodNextNote(NoteOctave note, const NoteSet& set) const
{
   if (m_recent_notes.empty())
   {
      return true;
   }
   const NoteOctave previous = m_recent_notes.front();
   if (std::ranges::contains(m_recent_notes, note)
       or toneIndex(note.note) == toneIndex(previous.note))
   {
      return false;
   }
   // Do not ask for the same fret twice in a row.
   return not set.position.has_value()
      or fretOfNote(note, *set.position) != fretOfNote(previous, *set.position);
}

void PracticeSession::showFreeplayNote(
   const Freeplay& freeplay,
   std::span<const NoteOctave> detected,
   TimePoint now)
{
   if (detected.empty())
   {
      return;
   }
   const NoteOctave highest = std::ranges::max(detected, {}, noteOctaveIndex);
   const SpelledNote spelled = spellNoteInKey(highest, freeplay.key_signature);
   if (noteOctaveIndex(spelled.note) < 0
       or mapNoteToStaffIndex(spelled.note) > MAX_FREEPLAY_POSITION)
   {
      return; // there are not enough ledger lines to notate it
   }
   m_notes = {spelled};
   setFeedback(Feedback::CORRECT, now);
}

void PracticeSession::setFeedback(Feedback feedback, TimePoint now)
{
   m_feedback = feedback;
   m_feedback_time = now;
   m_matched_notes.clear();
   m_ghost_notes.clear();
}

void PracticeSession::setIncorrectFeedback(std::span<const NoteOctave> detected, TimePoint now)
{
   setFeedback(Feedback::INCORRECT, now);

   const std::vector<int> detected_pitches = pitchSet(detected);
   for (const NoteOctave& note : target())
   {
      if (std::ranges::contains(detected_pitches, noteOctaveIndex(note)))
      {
         m_matched_notes.push_back(note);
      }
   }
   // With chords, only the matching notes glow; wrong notes are not shown.
   if (std::holds_alternative<NotePractice>(m_exercise))
   {
      std::ranges::transform(detected, std::back_inserter(m_ghost_notes), withOwnAccidental);
   }
}

std::size_t PracticeSession::randomIndex(std::size_t size)
{
   bs_assert(size > 0, "Nothing to choose from");
   return std::uniform_int_distribution<std::size_t>{0, size - 1}(m_random);
}
