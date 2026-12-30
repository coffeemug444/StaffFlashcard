#include "game/practiceHistory.hpp"
#include "game/practiceSelection.hpp"
#include "game/practiceSession.hpp"
#include "game/sessionListener.hpp"
#include "game/sessionSummary.hpp"
#include "game/settings.hpp"
#include "music/fretboard.hpp"
#include "platform/savedFiles.hpp"

#include <emscripten/bind.h>
#include <emscripten/val.h>

#include <chrono>
#include <cstdint>
#include <iterator>
#include <optional>
#include <random>
#include <set>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Everything the page needs of the app: what is chosen and kept, and the
// running session. The page only draws what this says and passes on what the
// player does. Times are in milliseconds, from performance.now().

namespace
{

using emscripten::val;

constexpr int MIN_ANSWERS_FOR_SUMMARY = 5;

PracticeSession::TimePoint timePoint(double milliseconds)
{
   return PracticeSession::TimePoint{
      std::chrono::duration_cast<PracticeSession::TimePoint::duration>(
         std::chrono::duration<double, std::milli>{milliseconds})};
}

template <typename Range, typename Convert>
val arrayOf(const Range& items, Convert convert)
{
   val out = val::array();
   for (const auto& item : items)
   {
      out.call<void>("push", convert(item));
   }
   return out;
}

val toVal(const FretPlace& place)
{
   val out = val::object();
   out.set("string", place.string);
   out.set("fret", place.fret);
   return out;
}

// Where a note is on the staff, counted in lines and spaces from the open low E
// string, and the accidental to draw: -1, 0 or 1 for flat, natural and sharp,
// or null.
val toVal(const SpelledNote& note)
{
   val out = val::object();
   out.set("name", pitchName(note.note));
   out.set("staff", mapNoteToStaffIndex(note.note));
   out.set(
      "accidental", note.accidental.has_value() ? val(static_cast<int>(*note.accidental)) : val::null());
   return out;
}

// The note as it is written without a key signature.
SpelledNote asWritten(NoteOctave note)
{
   const NoteModifier modifier = getModifier(note.note);
   return {
      .note = note,
      .accidental =
         modifier == NoteModifier::NATURAL ? std::nullopt : std::optional{modifier}};
}

val toVal(const PracticeSession::Target& target)
{
   val out = val::object();
   out.set("title", target.title);
   out.set("notes", arrayOf(target.notes, [](const SpelledNote& note) { return toVal(note); }));
   return out;
}

std::string_view nameOf(PracticeSession::Feedback feedback)
{
   switch (feedback)
   {
   case PracticeSession::Feedback::NONE: return "none";
   case PracticeSession::Feedback::CORRECT: return "correct";
   case PracticeSession::Feedback::INCORRECT: return "incorrect";
   }
   std::unreachable();
}

class Practice
{
public:
   // Takes what saved() returned last time, or the text of the desktop app's
   // staff_flashcard.dat; empty the first time.
   explicit Practice(const std::string& saved)
      : m_saved{read(saved)}
      , m_session{std::random_device{}(), m_history}
      , m_listener{m_session}
   {
      std::istringstream settings{m_saved.section(saved::SETTINGS)};
      m_settings = readSettings(settings);
      std::istringstream selection{m_saved.section(saved::SELECTION)};
      m_selection = readSelection(selection);
      // The only drill there is so far.
      setMode(m_selection, PracticeMode::POSITIONS);
      std::istringstream history{m_saved.section(saved::HISTORY)};
      m_history.read(history);
   }

   std::string saved()
   {
      std::ostringstream settings;
      writeSettings(settings, m_settings);
      m_saved.set(saved::SETTINGS, settings.str());
      std::ostringstream selection;
      writeSelection(selection, m_selection);
      m_saved.set(saved::SELECTION, selection.str());
      std::ostringstream history;
      m_history.write(history);
      m_saved.set(saved::HISTORY, history.str());

      std::ostringstream out;
      m_saved.write(out);
      return out.str();
   }

   std::string theme() const { return m_settings.theme == ThemeName::PAPER ? "paper" : "night"; }
   void setTheme(const std::string& name)
   {
      m_settings.theme = name == "paper" ? ThemeName::PAPER : ThemeName::NIGHT;
   }

   // { positions: [a boolean for each], sharps, flats, hint }
   val choices() const
   {
      val out = val::object();
      out.set("positions", arrayOf(m_selection.positions, [](bool chosen) { return val(chosen); }));
      out.set("sharps", m_selection.sharps);
      out.set("flats", m_selection.flats);
      out.set("hint", m_settings.practice.fretboard_hint);
      return out;
   }
   void choose(const val& choices)
   {
      for (std::size_t i = 0; i < m_selection.positions.size(); ++i)
      {
         m_selection.positions.at(i) = choices["positions"][i].as<bool>();
      }
      m_selection.sharps = choices["sharps"].as<bool>();
      m_selection.flats = choices["flats"].as<bool>();
      m_settings.practice.fretboard_hint = choices["hint"].as<bool>();
   }

   // The notes that the choices cover: how many there are, and which lines and
   // spaces of the staff they are on, from the lowest.
   val range() const
   {
      const std::optional<Exercise> exercise = buildExercise(m_selection);
      std::set<std::string> names;
      std::set<int> staff;
      if (exercise.has_value())
      {
         for (const NoteSet& set : std::get<NotePractice>(*exercise).sets)
         {
            for (const NoteOctave& note : set.notes)
            {
               names.insert(pitchName(note));
               staff.insert(mapNoteToStaffIndex(note));
            }
         }
      }
      val out = val::object();
      out.set("count", static_cast<int>(names.size()));
      out.set("staff", arrayOf(staff, [](int position) { return val(position); }));
      return out;
   }

   // Returns whether enough was chosen to start.
   bool start(double now)
   {
      std::optional<Exercise> exercise = buildExercise(m_selection);
      if (not exercise.has_value())
      {
         return false;
      }
      m_exercise_name = describeExercise(m_selection);
      m_listener.reset();
      m_session.start(
         *std::move(exercise),
         timePoint(now),
         {.sprint = false, .fretboard_hint = m_settings.practice.fretboard_hint});
      return true;
   }

   // Takes 16-bit mono samples at SAMPLE_RATE. Returns whether that answered
   // the target.
   bool hear(const val& samples, double now)
   {
      const auto heard = emscripten::convertJSArrayToNumberVector<std::int16_t>(samples);
      return m_listener.hear(heard, timePoint(now));
   }

   // Counts as hearing the right note once.
   bool cheat(double now) { return m_session.cheat(timePoint(now)); }

   // What to show:
   //    number     of the target since the start
   //    queue      the target and the next ones, see toVal()
   //    queueGrew  whether the last of them is new
   //    feedback   "none", "correct" or "incorrect", which fades with
   //    intensity  from 1 to 0
   //    ghosts     the wrong notes that were heard
   //    places     where to play the target; empty until that is revealed
   //    answers    how many there were
   val state(double now) const
   {
      const PracticeSession::TimePoint time = timePoint(now);
      const auto note = [](const SpelledNote& ghost) { return toVal(ghost); };
      val out = val::object();
      out.set("number", m_session.targetNumber());
      out.set(
         "queue",
         arrayOf(m_session.queue(), [](const PracticeSession::Target& t) { return toVal(t); }));
      out.set("queueGrew", m_session.queueGrew());
      out.set("feedback", std::string{nameOf(m_session.feedback())});
      out.set("intensity", m_session.feedbackIntensity(time));
      out.set("ghosts", arrayOf(m_session.ghostNotes(), note));
      out.set(
         "places",
         m_session.isRevealed(time)
            ? arrayOf(m_session.places(), [](const FretPlace& place) { return toVal(place); })
            : val::array());
      out.set("answers", static_cast<int>(m_session.answers().size()));
      return out;
   }

   // Ends the session. Returns its summary, or null if it was too short for
   // one. The date is YYYY-MM-DD. The slowest notes come first, each with its
   // name, how it is written, and how it went.
   val finish(const std::string& date)
   {
      const std::vector<Answer>& answers = m_session.answers();
      if (std::ssize(answers) < MIN_ANSWERS_FOR_SUMMARY)
      {
         return val::null();
      }
      const SessionSummary summary = summarise(answers);
      m_history.recordSession({
         .date = date,
         .answers = summary.answers,
         .average_seconds = summary.average_seconds,
         .mistakes = summary.mistakes,
         .exercise = m_exercise_name,
      });

      val out = val::object();
      out.set("answers", summary.answers);
      out.set("seconds", summary.average_seconds);
      out.set("mistakes", summary.mistakes);
      out.set("slowest", arrayOf(summary.items, [](const SessionSummary::Item& item) {
         val entry = val::object();
         // The item may name a string too: "B3 @G".
         const std::optional<NoteOctave> note =
            parsePitchName(std::string_view{item.name}.substr(0, item.name.find(' ')));
         entry.set("label", itemLabel(item.name));
         entry.set("note", note.has_value() ? toVal(asWritten(*note)) : val::null());
         entry.set("seconds", item.seconds);
         entry.set("mistakes", item.mistakes);
         return entry;
      }));
      out.set("places", arrayOf(summary.places, [](const SessionSummary::Place& place) {
         val entry = toVal(place.place);
         entry.set("seconds", place.seconds);
         return entry;
      }));
      return out;
   }

private:
   static SavedData read(const std::string& text)
   {
      std::istringstream in{text};
      return SavedData::read(in);
   }

   SavedData m_saved;
   Settings m_settings;
   PracticeSelection m_selection;
   PracticeHistory m_history;
   PracticeSession m_session;
   SessionListener m_listener;
   std::string m_exercise_name;
};

// The neck: { strings: [names], frets, positions: [{ name, frets }] }
val fretboard()
{
   val out = val::object();
   out.set("strings", arrayOf(STRING_NAMES, [](std::string_view name) {
      return val(std::string{name});
   }));
   out.set("frets", HIGHEST_FRET);
   val positions = val::array();
   for (std::size_t i = 0; i < FRET_POSITION_NAMES.size(); ++i)
   {
      val position = val::object();
      position.set("name", std::string{FRET_POSITION_NAMES.at(i)});
      position.set(
         "frets",
         arrayOf(fretsInPosition(static_cast<int>(i) + 1), [](int fret) { return val(fret); }));
      positions.call<void>("push", position);
   }
   out.set("positions", positions);
   return out;
}

} // namespace

EMSCRIPTEN_BINDINGS(practice)
{
   emscripten::function("fretboard", &fretboard);
   emscripten::class_<Practice>("Practice")
      .constructor<const std::string&>()
      .function("saved", &Practice::saved)
      .function("theme", &Practice::theme)
      .function("setTheme", &Practice::setTheme)
      .function("choices", &Practice::choices)
      .function("choose", &Practice::choose)
      .function("range", &Practice::range)
      .function("start", &Practice::start)
      .function("hear", &Practice::hear)
      .function("cheat", &Practice::cheat)
      .function("state", &Practice::state)
      .function("finish", &Practice::finish);
}
