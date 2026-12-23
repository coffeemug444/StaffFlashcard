#include "practiceSession.hpp"

#include "bs_assert.hpp"

#include <algorithm>
#include <array>
#include <utility>

namespace
{

using namespace std::chrono_literals;
using Milliseconds = std::chrono::duration<float, std::milli>;

constexpr auto NEW_TARGET_TIMEOUT = 500ms;
constexpr int CORRECT_GUESSES_TO_ADVANCE = 3;
// A ringing note drops out now and then, and may be misheard for a moment.
constexpr auto RINGING_PAUSE = 500ms;
constexpr int OTHER_DETECTIONS_TO_STOP_RINGING = 3;
// As many as a right note needs, so that a stray detection is no mistake.
constexpr int WRONG_DETECTIONS_FOR_MISTAKE = 3;
constexpr Milliseconds FEEDBACK_HOLD = 120ms;
constexpr Milliseconds FEEDBACK_FADE = 220ms;

constexpr std::chrono::duration<float> REVEAL_DELAY = 5s;

// While following a piece: how close together the notes of a chord are struck.
constexpr auto FOLLOW_TOGETHER = 400ms;
// How long after a step its last notes are still being found.
constexpr auto FOLLOW_SETTLE = 200ms;
// How far ahead the place is looked for when it was lost, and how many steps
// in a row have to be heard there.
constexpr std::size_t FOLLOW_SEARCH_STEPS = 10;
constexpr int FOLLOW_TRAIL_LENGTH = 3;
// The harmonics of a note, in semitones above it.
constexpr std::array<int, 4> HARMONICS_ABOVE = {12, 19, 24, 28};
// How long a note that was played is taken to ring on.
constexpr auto FOLLOW_RINGING = 1500ms;

constexpr auto SPRINT_COUNTDOWN = 3s;
constexpr auto SPRINT_DURATION = 60s;

constexpr std::size_t RECENT_COUNT = 3;
// The current note and the ones after it.
constexpr std::size_t READ_AHEAD_LENGTH = 4;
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
   m_queue.clear();
   m_recent_notes.clear();
   m_recent_chords.clear();
   m_next_step = 0;
   m_piece_finished = false;
   m_fingering.clear();
   m_left_pitches.clear();
   m_next_doubted = false;
   m_struck_pitches.clear();
   m_trails.clear();
   if (const auto* piece = std::get_if<Piece>(&m_exercise))
   {
      m_fingering = fingerSteps(piece->steps);
   }

   m_sprint_start.reset();
   if (options.sprint and not std::holds_alternative<Freeplay>(m_exercise)
       and not std::holds_alternative<Piece>(m_exercise))
   {
      m_sprint_start = now + SPRINT_COUNTDOWN;
   }
   chooseTarget(m_sprint_start.value_or(now));
}

bool PracticeSession::handleDetection(
   std::span<const NoteOctave> detected, TimePoint now, std::span<const NoteOctave> louder)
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
   if (follows())
   {
      std::erase_if(m_louder_pitches, [&](const auto& pitch) {
         return now - pitch.second > FOLLOW_TOGETHER;
      });
      const std::vector<int> wanted = pitchSet(target());
      for (const int pitch : pitchSet(louder))
      {
         // Not what still gets louder from the step before: its notes and
         // their harmonics.
         const bool left = now - m_target_time < FOLLOW_SETTLE;
         if (std::ranges::contains(wanted, pitch) and not left
             and not std::ranges::contains(m_louder_pitches, pitch, &std::pair<int, TimePoint>::first))
         {
            m_louder_pitches.emplace_back(pitch, now);
         }
      }
      return followPiece(detected, now);
   }

   // A target that repeats the previous one is not answered by its ringing.
   const bool ringing = isPreviousNoteRinging(detected, now);
   const bool correct = not ringing and pitchSet(detected) == pitchSet(target());
   const bool wrong = not correct and not ringing;
   if (correct)
   {
      setFeedback(Feedback::CORRECT, now);
   }
   else if (wrong)
   {
      setIncorrectFeedback(detected, now);
   }

   if (now < m_accept_guesses_from)
   {
      return false;
   }

   if (wrong)
   {
      noteWrongDetection(detected);
   }
   else
   {
      m_wrong_detections = 0;
   }

   m_correct_guesses = correct ? m_correct_guesses + 1 : 0;
   if (m_correct_guesses < CORRECT_GUESSES_TO_ADVANCE)
   {
      return false;
   }
   recordAnswer(now);
   chooseTarget(now);
   return true;
}

bool PracticeSession::followPiece(std::span<const NoteOctave> struck, TimePoint now)
{
   std::vector<int> pitches = pitchSet(struck);
   // The notes of a chord are heard one after the other. Those that come
   // after the step was left are not the next step being played.
   if (now - m_target_time < FOLLOW_SETTLE)
   {
      std::erase_if(pitches, [&](int pitch) { return std::ranges::contains(m_left_pitches, pitch); });
   }
   if (hearStep(pitches, now))
   {
      // A low note is found later than a high one, so the note of the next
      // step may have been heard just before this one, or with it.
      // That note counts for the next step then, as far as it goes.
      const bool next_was_heard = m_next_doubted and now - m_doubt_time < FOLLOW_TOGETHER;
      const std::vector<int> early = next_was_heard ? m_doubt_pitches : std::vector<int>{};
      const std::vector<int> heard = pitchSet(target());
      if (not leaveStep(now, false))
      {
         return false;
      }
      std::erase_if(pitches, [&](int pitch) { return std::ranges::contains(heard, pitch); });
      pitches.insert(pitches.end(), early.begin(), early.end());
      if (hearStep(pitches, now))
      {
         leaveStep(now, false);
      }
      return true;
   }
   // The player has gone on without this step, or it was too quiet to hear:
   // a note of the next step, and then one of the step after it, show that.
   // What belongs to this step says nothing about the next ones.
   std::erase_if(pitches, [&](int pitch) {
      return std::ranges::contains(pitchSet(target()), pitch);
   });
   const auto struck_in = [&](std::size_t ahead) {
      return m_queue.size() > ahead
         and std::ranges::any_of(m_queue[ahead].notes, [&](const SpelledNote& note) {
               return std::ranges::contains(pitches, noteOctaveIndex(note.note));
            });
   };
   // Not at once, though: that is the other note of the same chord.
   const auto since_doubt = now - m_doubt_time;
   if (m_next_doubted and since_doubt >= FOLLOW_SETTLE and since_doubt < FOLLOW_RINGING
       and struck_in(2))
   {
      leaveStep(now, true);
      leaveStep(now, false);
      return hearStep(pitches, now) ? leaveStep(now, false) or true : true;
   }
   if (not struck_in(1))
   {
      return findPlace(pitches, now);
   }
   // One note is not enough to go on without a step: a wrong note may be the
   // one that comes next, and a note that was played a moment ago gets louder
   // now and then while it rings.
   if (not m_next_doubted or since_doubt >= FOLLOW_RINGING)
   {
      m_next_doubted = true;
      m_doubt_time = now;
      m_doubt_pitches.clear();
   }
   m_doubt_pitches.insert(m_doubt_pitches.end(), pitches.begin(), pitches.end());
   return findPlace(pitches, now);
}

// A step that is too quiet to hear, followed by notes that ring, leaves the
// follower behind. It finds the place again when steps further on are heard
// one after the other, in order: a trail. Nothing less moves it that far.
bool PracticeSession::findPlace(std::span<const int> pitches, TimePoint now)
{
   const Piece& piece = std::get<Piece>(m_exercise);
   const std::size_t current = m_next_step - m_queue.size();
   const std::size_t last = std::min(current + FOLLOW_SEARCH_STEPS, piece.steps.size() - 1);
   std::erase_if(m_trails, [&](const Trail& trail) {
      return trail.step <= current or now - trail.time >= FOLLOW_RINGING;
   });
   const auto trail_to = [&](std::size_t step) {
      return std::ranges::find(m_trails, step, &Trail::step);
   };
   // From the far end, so that notes which are heard together are not taken
   // for one step after the other.
   for (std::size_t step = last; step > current; --step)
   {
      const bool struck = std::ranges::any_of(piece.steps.at(step), [&](const NoteOctave& note) {
         return std::ranges::contains(pitches, noteOctaveIndex(note));
      });
      if (not struck)
      {
         continue;
      }
      const auto before = trail_to(step - 1);
      const int length = before != m_trails.end() and before->time < now ? before->length + 1 : 1;
      if (const auto old = trail_to(step); old == m_trails.end())
      {
         m_trails.push_back({.step = step, .length = length, .time = now});
      }
      else if (length >= old->length)
      {
         *old = {.step = step, .length = length, .time = now};
      }
      if (length < FOLLOW_TRAIL_LENGTH)
      {
         continue;
      }
      // The steps of the trail were played, those before it were not.
      for (std::size_t left = current; left <= step; ++left)
      {
         if (not leaveStep(now, left + FOLLOW_TRAIL_LENGTH <= step))
         {
            break;
         }
      }
      m_trails.clear();
      return true;
   }
   return false;
}

bool PracticeSession::hearStep(std::span<const int> pitches, TimePoint now)
{
   std::erase_if(m_struck_pitches, [&](const auto& pitch) {
      return now - pitch.second > FOLLOW_TOGETHER;
   });
   const std::vector<int> wanted = pitchSet(target());
   for (const int pitch : pitches)
   {
      const bool is_new = not std::ranges::contains(
         m_struck_pitches, pitch, &std::pair<int, TimePoint>::first);
      if (std::ranges::contains(wanted, pitch) and is_new)
      {
         m_struck_pitches.emplace_back(pitch, now);
      }
   }
   // A whole chord is rarely heard: its notes hide each other. Half of them
   // have to be struck, and a second note has to get louder at least: one
   // note alone is not the step.
   // A note that is a harmonic of a lower one cannot be told from it, and
   // comes with it.
   const auto struck = [&](int pitch) {
      return std::ranges::contains(m_struck_pitches, pitch, &std::pair<int, TimePoint>::first);
   };
   const auto louder = [&](int pitch) {
      return std::ranges::contains(m_louder_pitches, pitch, &std::pair<int, TimePoint>::first);
   };
   const auto heard = std::ranges::count_if(wanted, [&](int pitch) {
      return struck(pitch) or louder(pitch)
         or std::ranges::any_of(HARMONICS_ABOVE, [&](int above) { return struck(pitch - above); });
   });
   return m_struck_pitches.size() >= (wanted.size() + 1) / 2
      and static_cast<std::size_t>(heard) >= std::min<std::size_t>(wanted.size(), 2);
}

bool PracticeSession::leaveStep(TimePoint now, bool missed)
{
   m_struck_pitches.clear();
   m_louder_pitches.clear();
   m_next_doubted = false;
   // A step that was not played leaves nothing behind that could still be
   // heard, and what was left before it still counts.
   if (not missed)
   {
      m_left_pitches = pitchSet(target());
   }
   m_mistake = missed;
   recordAnswer(now);
   if (m_queue.size() == 1)
   {
      m_piece_finished = true;
      return false;
   }
   chooseTarget(now);
   return true;
}

void PracticeSession::handleAttack()
{
   if (follows())
   {
      return; // the notes that were struck are what is reported
   }
   m_ringing_pitches.clear();
}

bool PracticeSession::cheat(TimePoint now)
{
   if (std::holds_alternative<Freeplay>(m_exercise))
   {
      return false;
   }
   m_cheated = true;
   if (follows())
   {
      return phase(now) == Phase::PLAYING and leaveStep(now, false);
   }
   m_ringing_pitches.clear();
   return handleDetection(target(), now);
}

PracticeSession::Phase PracticeSession::phase(TimePoint now) const
{
   if (m_piece_finished)
   {
      return Phase::FINISHED;
   }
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
      std::ranges::transform(notes(), std::back_inserter(out), &SpelledNote::note);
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
   if (places().empty() or isSprint() or not m_options.fretboard_hint)
   {
      return 0.f;
   }
   const std::chrono::duration<float> revealed = (now - m_target_time) - REVEAL_DELAY;
   return std::max(revealed.count(), 0.f);
}

void PracticeSession::recordAnswer(TimePoint now)
{
   if (m_cheated)
   {
      return;
   }
   const float seconds = std::chrono::duration<float>{now - m_target_time}.count();
   const Target& target = current();
   // How long a note of a piece takes says more about its rhythm than about
   // how well the player knows the note.
   if (not std::holds_alternative<Piece>(m_exercise))
   {
      m_history.recordAnswer(target.item, seconds, m_mistake);
   }
   m_answers.push_back({
      .item = target.item,
      .seconds = seconds,
      .places = target.places,
      .mistake = m_mistake,
   });
}

void PracticeSession::noteWrongDetection(std::span<const NoteOctave> detected)
{
   if (not judgesWrongNotes())
   {
      return;
   }
   std::vector<int> pitches = pitchSet(detected);
   m_wrong_detections = pitches == m_wrong_pitches ? m_wrong_detections + 1 : 1;
   m_wrong_pitches = std::move(pitches);
   if (m_wrong_detections >= WRONG_DETECTIONS_FOR_MISTAKE)
   {
      m_mistake = true;
   }
}

void PracticeSession::chooseTarget(TimePoint now)
{
   ++m_target_number;
   m_ringing_pitches.clear();
   if (not std::holds_alternative<ChordPractice>(m_exercise) and not m_queue.empty())
   {
      m_ringing_pitches = pitchSet(target());
   }
   m_ringing_time = now;
   m_other_detections = 0;

   if (not m_queue.empty())
   {
      m_queue.pop_front();
   }
   const std::size_t kept = m_queue.size();
   if (const auto* piece = std::get_if<Piece>(&m_exercise))
   {
      bs_assert(not piece->steps.empty(), "The piece has no notes");
      while (m_queue.size() < READ_AHEAD_LENGTH and m_next_step < piece->steps.size())
      {
         m_queue.push_back(pieceTarget(*piece, m_next_step));
         ++m_next_step;
      }
   }
   else if (const auto* notes = std::get_if<NotePractice>(&m_exercise))
   {
      while (m_queue.size() < READ_AHEAD_LENGTH)
      {
         m_queue.push_back(chooseNote(*notes));
      }
   }
   else if (const auto* chords = std::get_if<ChordPractice>(&m_exercise))
   {
      m_queue.push_back(chooseChord(*chords));
   }
   else
   {
      m_queue.push_back(
         {.title = std::get<Freeplay>(m_exercise).name,
          .detail = "Freeplay",
          .notes = {},
          .places = {},
          .item = {}});
   }
   m_queue_grew = m_queue.size() > kept;

   m_cheated = false;
   m_mistake = false;
   m_wrong_pitches.clear();
   m_wrong_detections = 0;
   m_target_time = now;
   m_accept_guesses_from = now + NEW_TARGET_TIMEOUT;
   m_correct_guesses = 0;
   m_feedback = Feedback::NONE;
   m_matched_notes.clear();
   m_ghost_notes.clear();
}

PracticeSession::Target PracticeSession::chooseNote(const NotePractice& practice)
{
   std::vector<std::discrete_distribution<std::size_t>> distributions;
   for (const NoteSet& set : practice.sets)
   {
      std::vector<std::string> items;
      for (const NoteOctave& note : set.notes)
      {
         items.push_back(noteItem(note, placesInSet(note, set)));
      }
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
      remember(m_recent_notes, note);
      std::vector<FretPlace> places = placesInSet(note, set);
      std::string item = noteItem(note, places);
      return {
         .title = set.name,
         .detail = {},
         .notes = {practice.key_signature.has_value()
                      ? spellInKey(note, *practice.key_signature)
                      : withOwnAccidental(note)},
         .places = std::move(places),
         .item = std::move(item),
      };
   }
}

PracticeSession::Target PracticeSession::chooseChord(const ChordPractice& practice)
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
      remember(m_recent_chords, chord);
      Target target{
         .title = set.name,
         .detail = set.detail,
         .notes = {},
         .places = fingeringOf(chord, set),
         .item = set.name,
      };
      std::ranges::transform(chord, std::back_inserter(target.notes), withOwnAccidental);
      return target;
   }
}

PracticeSession::Target PracticeSession::pieceTarget(const Piece& piece, std::size_t step) const
{
   const std::vector<NoteOctave>& notes = piece.steps.at(step);
   Target target{
      .title = piece.title,
      .detail = std::to_string(step + 1) + " of " + std::to_string(piece.steps.size()),
      .notes = {},
      .places = m_fingering.at(step),
      .item = {},
   };
   for (const NoteOctave& note : notes)
   {
      target.notes.push_back(spellInKey(note, piece.key_signature));
      target.item += (target.item.empty() ? "" : " + ") + pitchName(note);
   }
   return target;
}

bool PracticeSession::readsAhead() const
{
   return std::holds_alternative<Piece>(m_exercise)
      or std::holds_alternative<NotePractice>(m_exercise);
}

bool PracticeSession::judgesWrongNotes() const
{
   return std::holds_alternative<NotePractice>(m_exercise);
}

const KeySignature* PracticeSession::keySignature() const
{
   if (const auto* practice = std::get_if<NotePractice>(&m_exercise))
   {
      return practice->key_signature.has_value() ? &*practice->key_signature : nullptr;
   }
   const auto* piece = std::get_if<Piece>(&m_exercise);
   return piece != nullptr ? &piece->key_signature : nullptr;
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
   current().notes = {spelled};
   setFeedback(Feedback::CORRECT, now);
}

bool PracticeSession::isPreviousNoteRinging(
   std::span<const NoteOctave> detected,
   TimePoint now)
{
   if (now - m_ringing_time > RINGING_PAUSE)
   {
      m_ringing_pitches.clear();
   }
   if (m_ringing_pitches.empty())
   {
      return false;
   }
   if (pitchSet(detected) == m_ringing_pitches)
   {
      m_ringing_time = now;
      m_other_detections = 0;
      return true;
   }
   ++m_other_detections;
   if (m_other_detections >= OTHER_DETECTIONS_TO_STOP_RINGING)
   {
      m_ringing_pitches.clear();
   }
   return false;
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
   if (judgesWrongNotes())
   {
      const KeySignature* key = keySignature();
      for (const NoteOctave& note : detected)
      {
         m_ghost_notes.push_back(
            key != nullptr ? spellNoteInKey(note, *key) : withOwnAccidental(note));
      }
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
   const std::vector<double> weights = m_history.weights(items);
   return {weights.begin(), weights.end()};
}
