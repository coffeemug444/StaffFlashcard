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
constexpr int WRONG_GUESSES_TO_MISS = 3;
constexpr Milliseconds FEEDBACK_HOLD = 120ms;
constexpr Milliseconds FEEDBACK_FADE = 220ms;

constexpr std::chrono::duration<float> REVEAL_DELAY = 5s;

constexpr auto SPRINT_COUNTDOWN = 3s;
constexpr auto SPRINT_DURATION = 60s;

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

PracticeSession::PracticeSession(std::mt19937::result_type seed, PracticeHistory& history)
   : m_random{seed}
   , m_history{history}
{
}

void PracticeSession::start(Exercise exercise, TimePoint now, PracticeOptions options)
{
   m_exercise = std::move(exercise);
   m_options = options;
   m_answers.clear();
   m_target_number = 0;
   m_skipped = false;
   m_streak = 0;
   m_previous_pitches.clear();
   m_notes.clear();
   m_places.clear();
   m_recent_notes.clear();
   m_recent_chords.clear();

   m_sprint_start.reset();
   if (options.sprint and not std::holds_alternative<Freeplay>(m_exercise))
   {
      m_sprint_start = now + SPRINT_COUNTDOWN;
   }
   chooseTarget(m_sprint_start.value_or(now));
}

bool PracticeSession::handleDetection(std::span<const NoteOctave> detected, TimePoint now)
{
   if (phase(now) != Phase::PLAYING)
   {
      return false;
   }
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
   // Chords are often recognised a few notes at a time, which is not a mistake.
   const bool wrong = not correct and std::holds_alternative<NotePractice>(m_exercise)
      and pitchSet(detected) != m_previous_pitches;
   m_wrong_guesses = wrong ? m_wrong_guesses + 1 : 0;
   if (m_wrong_guesses >= WRONG_GUESSES_TO_MISS)
   {
      m_streak = 0;
   }
   if (m_correct_guesses < CORRECT_GUESSES_TO_ADVANCE)
   {
      return false;
   }
   m_skipped = false;
   if (not m_cheated)
   {
      m_streak = isRevealed(now) ? 0 : m_streak + 1;
      recordAnswer(std::chrono::duration<float>{now - m_target_time}.count(), false);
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
   m_cheated = true;
   return handleDetection(target(), now);
}

PracticeSession::Phase PracticeSession::phase(TimePoint now) const
{
   if (not m_sprint_start.has_value())
   {
      return Phase::PLAYING;
   }
   if (now < *m_sprint_start)
   {
      return Phase::COUNTDOWN;
   }
   return now < *m_sprint_start + SPRINT_DURATION ? Phase::PLAYING : Phase::FINISHED;
}

float PracticeSession::secondsUntilStart(TimePoint now) const
{
   const std::chrono::duration<float> remaining = m_sprint_start.value_or(now) - now;
   return std::max(remaining.count(), 0.f);
}

float PracticeSession::secondsLeft(TimePoint now) const
{
   const std::chrono::duration<float> remaining =
      m_sprint_start.value_or(now) + SPRINT_DURATION - now;
   return std::clamp(
      remaining.count(), 0.f, std::chrono::duration<float>{SPRINT_DURATION}.count());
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
   if (m_places.empty() or isSprint())
   {
      return 0.f;
   }
   const std::chrono::duration<float> revealed = (now - m_target_time) - REVEAL_DELAY;
   return std::max(revealed.count(), 0.f);
}

void PracticeSession::skip(TimePoint now)
{
   if (phase(now) != Phase::PLAYING or std::holds_alternative<Freeplay>(m_exercise))
   {
      return;
   }
   m_skipped = true;
   m_streak = 0;
   recordAnswer(PracticeHistory::MISS_SECONDS, true);
   chooseTarget(now);
}

float PracticeSession::lockOnProgress() const
{
   return static_cast<float>(m_correct_guesses) / CORRECT_GUESSES_TO_ADVANCE;
}

int PracticeSession::score() const
{
   return static_cast<int>(std::ranges::count(m_answers, false, &Answer::skipped));
}

void PracticeSession::recordAnswer(float seconds, bool skipped)
{
   m_history.recordAnswer(m_item, seconds);
   m_answers.push_back(
      {.item = m_item, .seconds = seconds, .places = m_places, .skipped = skipped});
}

void PracticeSession::chooseTarget(TimePoint now)
{
   m_previous_pitches = pitchSet(target());
   ++m_target_number;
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

   m_cheated = false;
   m_target_time = now;
   m_accept_guesses_from = now + NEW_TARGET_TIMEOUT;
   m_correct_guesses = 0;
   m_wrong_guesses = 0;
   m_feedback = Feedback::NONE;
   m_matched_notes.clear();
   m_ghost_notes.clear();
}

void PracticeSession::chooseNote(const NotePractice& practice)
{
   std::vector<std::discrete_distribution<std::size_t>> distributions;
   for (const NoteSet& set : practice.sets)
   {
      std::vector<std::string> items;
      std::ranges::transform(set.notes, std::back_inserter(items), pitchName);
      distributions.push_back(distributionOver(items));
   }

   for (int attempt = 1;; ++attempt)
   {
      const std::size_t set_index = randomIndex(practice.sets.size());
      const NoteSet& set = practice.sets.at(set_index);
      const NoteOctave note = set.notes.at(distributions.at(set_index)(m_random));
      if (attempt < MAX_CHOICE_ATTEMPTS and not isGoodNextNote(note, set))
      {
         continue;
      }
      m_title = set.name;
      m_detail.clear();
      m_notes = {withOwnAccidental(note)};
      m_places = placesInSet(note, set);
      m_item = pitchName(note);
      remember(m_recent_notes, note);
      return;
   }
}

void PracticeSession::chooseChord(const ChordPractice& practice)
{
   std::vector<std::string> items;
   std::ranges::transform(practice.sets, std::back_inserter(items), &ChordSet::name);
   std::discrete_distribution<std::size_t> distribution = distributionOver(items);

   for (int attempt = 1;; ++attempt)
   {
      const ChordSet& set = practice.sets.at(distribution(m_random));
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
      m_item = set.name;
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

std::discrete_distribution<std::size_t> PracticeSession::distributionOver(
   std::span<const std::string> items) const
{
   bs_assert(not items.empty(), "Nothing to choose from");
   const std::vector<double> weights =
      m_options.smart ? m_history.weights(items) : std::vector<double>(items.size(), 1.0);
   return {weights.begin(), weights.end()};
}
