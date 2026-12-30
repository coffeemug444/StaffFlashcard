#include "audio/inputGain.hpp"
#include "audio/pitch.hpp"
#include "audio/windowStream.hpp"
#include "game/practiceHistory.hpp"
#include "game/practiceSelection.hpp"
#include "game/practiceSession.hpp"
#include "game/sessionListener.hpp"
#include "game/settings.hpp"
#include "music/chords.hpp"
#include "music/fretboard.hpp"
#include "music/intervals.hpp"
#include "music/noteLayout.hpp"
#include "music/scales.hpp"
#include "platform/savedFiles.hpp"

#include <emscripten/bind.h>
#include <emscripten/val.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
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

// Notes that are played together, each with
//    name        "F#4"
//    staff       where it is, counted in lines and spaces from the open low E
//                string
//    accidental  the one to draw: -1, 0 or 1 for flat, natural and sharp, or
//                null
//    column      of the accidental, counted leftwards from the note
//    aside       whether the head is moved to the right of the others
val notesToVal(std::span<const SpelledNote> notes)
{
   std::vector<NoteOctave> pitches;
   std::ranges::transform(notes, std::back_inserter(pitches), &SpelledNote::note);
   const std::vector<bool> aside = headsMovedAside(pitches);
   const std::vector<int> columns = accidentalColumns(notes);
   val out = val::array();
   for (std::size_t i = 0; i < notes.size(); ++i)
   {
      const SpelledNote& note = notes[i];
      val entry = val::object();
      entry.set("name", pitchName(note.note));
      entry.set("staff", mapNoteToStaffIndex(note.note));
      entry.set(
         "accidental",
         note.accidental.has_value() ? val(static_cast<int>(*note.accidental)) : val::null());
      entry.set("column", columns.at(i));
      entry.set("aside", static_cast<bool>(aside.at(i)));
      out.call<void>("push", entry);
   }
   return out;
}

// { accidental, staff: [where each sign is] }, or null.
val toVal(const KeySignature* key)
{
   if (key == nullptr)
   {
      return val::null();
   }
   val out = val::object();
   out.set("accidental", static_cast<int>(key->accidental));
   out.set("staff", arrayOf(key->positions, [](const NoteOctave& sign) {
      return val(mapNoteToStaffIndex(sign));
   }));
   return out;
}

val numbers(const std::vector<int>& values)
{
   return arrayOf(values, [](int value) { return val(value); });
}

// A part of the neck: { frets, strings }, where null stands for all of them. The
// whole neck is no part: null.
val partOfNeck(const val& frets, const val& strings)
{
   if (frets.isNull() and strings.isNull())
   {
      return val::null();
   }
   val out = val::object();
   out.set("frets", frets);
   out.set("strings", strings);
   return out;
}

// What a target is called, and which part of the neck it is asked from.
val toVal(const PracticeSession::Target& target, const Exercise& exercise)
{
   std::string title = target.title;
   std::string label = target.title; // where there is little room
   std::string detail = target.detail;
   if (std::holds_alternative<NotePractice>(exercise))
   {
      if (target.position.has_value())
      {
         title = "Position " + target.title;
      }
      else if (target.string.has_value())
      {
         const bool outer = *target.string == 0 or *target.string == STRING_COUNT - 1;
         title = std::string{not outer ? "" : *target.string == 0 ? "Low " : "High "}
            + target.title + " string";
      }
   }
   std::vector<int> strings;
   if (target.string.has_value())
   {
      strings = {*target.string};
   }
   else if (std::holds_alternative<ChordPractice>(exercise) and target.position.has_value())
   {
      // Guitarists count the strings from the highest, from 1.
      std::string numbers;
      for (const FretPlace& place : target.places)
      {
         strings.push_back(place.string);
         numbers += (numbers.empty() ? "" : "-") + std::to_string(STRING_COUNT - place.string);
      }
      detail = "Position " + std::string{FRET_POSITION_NAMES.at(*target.position - 1)}
         + ", strings " + numbers;
   }
   val out = val::object();
   out.set("title", title);
   out.set("label", label);
   out.set("detail", detail);
   out.set("notes", notesToVal(target.notes));
   out.set(
      "part",
      partOfNeck(
         target.position.has_value() ? numbers(fretsInPosition(*target.position)) : val::null(),
         strings.empty() ? val::null() : numbers(strings)));
   return out;
}

const KeySignature* keySignatureOf(const Exercise& exercise)
{
   const auto* notes = std::get_if<NotePractice>(&exercise);
   return notes != nullptr and notes->key_signature.has_value() ? &*notes->key_signature
                                                                : nullptr;
}

// What one target of the exercise is called.
std::string unitOf(const Exercise& exercise)
{
   const auto* chords = std::get_if<ChordPractice>(&exercise);
   return chords != nullptr ? chords->unit : "note";
}

// The drills, as the page calls them.
constexpr std::array<std::pair<std::string_view, PracticeMode>, 4> DRILLS = {{
   {"scales", PracticeMode::SCALES},
   {"positions", PracticeMode::POSITIONS},
   {"strings", PracticeMode::STRINGS},
   {"chords", PracticeMode::CHORDS},
}};

val flags(std::span<const bool> values)
{
   return arrayOf(values, [](bool value) { return val(value); });
}

void readFlags(const val& from, std::span<bool> to)
{
   for (std::size_t i = 0; i < to.size(); ++i)
   {
      to[i] = from[i].as<bool>();
   }
}

val choiceToVal(const std::optional<std::size_t>& choice)
{
   return choice.has_value() ? val(static_cast<int>(*choice)) : val::null();
}

std::optional<std::size_t> readChoice(const val& from)
{
   return from.isNull() ? std::nullopt : std::optional{from.as<std::size_t>()};
}

// The strings that are selected, if any are.
std::vector<int> selectedIndices(std::span<const bool> values)
{
   std::vector<int> out;
   for (std::size_t i = 0; i < values.size(); ++i)
   {
      if (values[i])
      {
         out.push_back(static_cast<int>(i));
      }
   }
   return out;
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
      // Only the drills are here so far.
      setMode(
         m_selection,
         m_selection.last_modes.at(static_cast<std::size_t>(PracticeSection::DRILL)));
      removeUnofferedChoices();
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

   // Everything that can be chosen. Lists have a boolean for each entry of the
   // same list in catalogue(), root and scale are an index or null, and
   // `available` says which entries can be chosen along with the rest.
   val choices() const
   {
      val out = val::object();
      const auto drill = std::ranges::find(
         DRILLS, m_selection.mode, &std::pair<std::string_view, PracticeMode>::second);
      out.set("drill", std::string{drill->first});
      out.set("root", choiceToVal(m_selection.root));
      out.set("scale", choiceToVal(m_selection.scale));
      out.set("positions", flags(m_selection.positions));
      out.set("strings", flags(m_selection.strings));
      out.set("intervals", flags(m_selection.intervals));
      out.set("qualities", flags(m_selection.chord_qualities));
      out.set("chordPositions", flags(m_selection.chord_positions));
      out.set("topThree", m_selection.top_three_strings);
      out.set("sharps", m_selection.sharps);
      out.set("flats", m_selection.flats);
      out.set("hint", m_settings.practice.fretboard_hint);
      out.set("advanced", m_settings.advanced);

      const auto available = [&](std::size_t count, auto is_available) {
         val list = val::array();
         for (std::size_t i = 0; i < count; ++i)
         {
            list.call<void>("push", static_cast<bool>(is_available(m_selection, i)));
         }
         return list;
      };
      val offered = val::object();
      offered.set("strings", available(m_selection.strings.size(), isStringAvailable));
      offered.set("intervals", available(m_selection.intervals.size(), isIntervalAvailable));
      offered.set("qualities", available(m_selection.chord_qualities.size(), isQualityAvailable));
      out.set("available", offered);
      return out;
   }

   // Takes what choices() returned, with changes. What cannot be chosen along
   // with the rest is deselected.
   void choose(const val& choices)
   {
      const auto drill = std::ranges::find(
         DRILLS,
         choices["drill"].as<std::string>(),
         &std::pair<std::string_view, PracticeMode>::first);
      setMode(m_selection, drill->second);
      m_selection.root = readChoice(choices["root"]);
      m_selection.scale = readChoice(choices["scale"]);
      readFlags(choices["positions"], m_selection.positions);
      readFlags(choices["strings"], m_selection.strings);
      readFlags(choices["intervals"], m_selection.intervals);
      readFlags(choices["qualities"], m_selection.chord_qualities);
      readFlags(choices["chordPositions"], m_selection.chord_positions);
      m_selection.top_three_strings = choices["topThree"].as<bool>();
      m_selection.sharps = choices["sharps"].as<bool>();
      m_selection.flats = choices["flats"].as<bool>();
      m_settings.practice.fretboard_hint = choices["hint"].as<bool>();
      m_settings.advanced = choices["advanced"].as<bool>();
      removeUnofferedChoices();
   }

   // What the choices cover:
   //    count   how many different notes, chords or intervals
   //    unit    which of these it is
   //    staff   the lines and spaces of the staff they are on, from the lowest
   //    key     the key signature, see toVal()
   //    part    the part of the neck, or null if none was chosen
   //    places  of a scale: { string, fret, root }
   val preview() const
   {
      const std::optional<Exercise> exercise = buildExercise(m_selection);
      std::set<std::string> names;
      std::set<int> staff;
      val places = val::array();
      if (exercise.has_value())
      {
         if (const auto* practice = std::get_if<NotePractice>(&*exercise))
         {
            for (const NoteSet& set : practice->sets)
            {
               for (const NoteOctave& note : set.notes)
               {
                  names.insert(pitchName(note));
                  staff.insert(mapNoteToStaffIndex(note));
                  if (m_selection.mode == PracticeMode::SCALES)
                  {
                     addPlaces(places, note);
                  }
               }
            }
         }
         else
         {
            for (const ChordSet& set : std::get<ChordPractice>(*exercise).sets)
            {
               names.insert(set.name);
               for (const Chord& chord : set.chords)
               {
                  for (const NoteOctave& note : chord)
                  {
                     staff.insert(mapNoteToStaffIndex(note));
                  }
               }
            }
         }
      }
      val out = val::object();
      out.set("count", static_cast<int>(names.size()));
      out.set("unit", exercise.has_value() ? unitOf(*exercise) : "");
      out.set("staff", arrayOf(staff, [](int position) { return val(position); }));
      out.set("key", exercise.has_value() ? toVal(keySignatureOf(*exercise)) : val::null());
      out.set("part", chosenPart());
      out.set("places", places);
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
      m_listener.reset();
      m_session.start(
         *std::move(exercise),
         timePoint(now),
         {.sprint = false, .fretboard_hint = m_settings.practice.fretboard_hint});
      return true;
   }

   // Another input was opened, which may be louder or quieter.
   void changeInput()
   {
      m_gain.reset();
      m_listener.reset();
      m_tuner_stream.reset();
      m_tuning.reset();
   }

   // Takes mono samples between -1 and 1 at SAMPLE_RATE. Returns whether that
   // answered the target.
   bool hear(const val& samples, double now)
   {
      return m_listener.hear(amplify(samples), timePoint(now));
   }

   // Takes the same samples to tune a string. Returns the open string that is
   // closest to what was heard last, or null if that was too long ago:
   //    string  from the low E string, from 0
   //    cents   how far it is out of tune; positive if it is sharp
   //    inTune  whether that is close enough
   val tune(const val& samples, double now)
   {
      const PracticeSession::TimePoint time = timePoint(now);
      m_tuner_stream.add(amplify(samples), [&](WindowStream::Window window) {
         const std::optional<float> frequency = measurePitch(window).frequency;
         if (not frequency.has_value())
         {
            return;
         }
         StringTuning tuning = closestString(*frequency);
         if (m_tuning.has_value() and m_tuning->string == tuning.string)
         {
            tuning.cents = std::lerp(m_tuning->cents, tuning.cents, TUNING_STEP);
         }
         m_tuning = tuning;
         m_tuning_time = time;
      });
      if (m_tuning.has_value() and time - m_tuning_time > KEEP_TUNING)
      {
         m_tuning.reset();
      }
      if (not m_tuning.has_value())
      {
         return val::null();
      }
      val out = val::object();
      out.set("string", m_tuning->string);
      out.set("cents", m_tuning->cents);
      out.set("inTune", std::abs(m_tuning->cents) <= IN_TUNE_CENTS);
      return out;
   }

   // How loud the last samples were once amplified, in decibels below full scale.
   double level() const { return 20.0 * std::log10(std::max(m_level, 1.0) / 32768.0); }

   // Counts as hearing the right note once.
   bool cheat(double now) { return m_session.cheat(timePoint(now)); }

   // What to show:
   //    number     of the target since the start
   //    unit       what a target is called: "note", "chord" or "interval"
   //    queue      the target and the next ones, see toVal()
   //    readsAhead whether there can be next ones
   //    key        the key signature
   //    heard      for each note of the target, whether it glows
   //    ghosts     the wrong notes that were heard
   //    intensity  of both, which fades from 1 to 0
   //    places     where to play the target; empty until that is revealed
   //    answers    how many there were
   val state(double now) const
   {
      using Feedback = PracticeSession::Feedback;
      const PracticeSession::TimePoint time = timePoint(now);
      val out = val::object();
      out.set("number", m_session.targetNumber());
      out.set("unit", unitOf(m_session.exercise()));
      out.set("queue", arrayOf(m_session.queue(), [&](const PracticeSession::Target& target) {
         return toVal(target, m_session.exercise());
      }));
      out.set("readsAhead", m_session.readsAhead());
      out.set("key", toVal(keySignatureOf(m_session.exercise())));
      out.set("heard", arrayOf(m_session.notes(), [&](const SpelledNote& note) {
         return val(
            m_session.feedback() == Feedback::CORRECT
            or std::ranges::contains(m_session.matchedNotes(), note.note));
      }));
      out.set("ghosts", notesToVal(m_session.ghostNotes()));
      out.set("intensity", m_session.feedbackIntensity(time));
      out.set("places", placesToVal(m_session.isRevealed(time) ? m_session.places() : NO_PLACES));
      out.set("answers", static_cast<int>(m_session.answers().size()));
      return out;
   }

private:
   inline static const std::vector<FretPlace> NO_PLACES{};
   // How far the shown tuning goes towards each measurement, so that it is
   // steady enough to read, and how long it stays when the string is silent.
   static constexpr float TUNING_STEP = 0.35f;
   static constexpr std::chrono::milliseconds KEEP_TUNING{1500};

   std::vector<std::int16_t> amplify(const val& samples)
   {
      std::vector<std::int16_t> heard =
         m_gain.amplify(emscripten::convertJSArrayToNumberVector<float>(samples));
      double sum = 0.0;
      for (const double sample : heard)
      {
         sum += sample * sample;
      }
      m_level = std::sqrt(sum / std::max(1.0, static_cast<double>(heard.size())));
      return heard;
   }

   static val placesToVal(const std::vector<FretPlace>& places)
   {
      return arrayOf(places, [](const FretPlace& place) { return toVal(place); });
   }

   void removeUnofferedChoices()
   {
      removeUnavailableChoices(m_selection);
      if (not m_settings.advanced)
      {
         removeAdvancedChoices(m_selection);
      }
   }

   // Everywhere the note of the chosen scale can be played.
   void addPlaces(const val& places, NoteOctave note) const
   {
      const Note root = ROOT_NOTES.at(m_selection.root.value());
      for (const FretPlace& place : placesOfNote(note))
      {
         val entry = toVal(place);
         entry.set("root", toneIndex(note.note) == toneIndex(root));
         places.call<void>("push", entry);
      }
   }

   val chosenPart() const
   {
      const auto fretsOf = [](std::span<const bool> positions) {
         std::set<int> frets;
         for (const int position : selectedIndices(positions))
         {
            for (const int fret : fretsInPosition(position + 1))
            {
               frets.insert(fret);
            }
         }
         return arrayOf(frets, [](int fret) { return val(fret); });
      };
      switch (m_selection.mode)
      {
      case PracticeMode::POSITIONS:
         return partOfNeck(fretsOf(m_selection.positions), val::null());
      case PracticeMode::STRINGS:
         return partOfNeck(val::null(), numbers(selectedIndices(m_selection.strings)));
      case PracticeMode::CHORDS:
         return partOfNeck(
            fretsOf(m_selection.chord_positions),
            m_selection.top_three_strings ? numbers({3, 4, 5}) : val::null());
      default: return val::null();
      }
   }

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
   InputGain m_gain;
   double m_level{0.0};
   WindowStream m_tuner_stream;
   std::optional<StringTuning> m_tuning;
   PracticeSession::TimePoint m_tuning_time;
};

// The names of everything that can be chosen, what there is of a neck, and how
// many cents off is still in tune.
val catalogue()
{
   const auto text = [](std::string_view name) { return val(std::string{name}); };
   val out = val::object();
   out.set("frets", HIGHEST_FRET);
   out.set("inTuneCents", IN_TUNE_CENTS);
   out.set("roots", arrayOf(ROOT_NOTES, [&](Note note) { return text(noteName(note)); }));
   out.set("scales", arrayOf(SCALES, [&](const ScaleSpec& scale) { return text(scale.label); }));
   out.set("strings", arrayOf(STRING_NAMES, text));
   out.set("intervals", arrayOf(INTERVALS, [&](const Interval& interval) {
      val entry = val::object();
      entry.set("label", text(interval.short_label));
      entry.set("name", text(interval.name));
      return entry;
   }));
   out.set("qualities", arrayOf(allChordQualities(), [&](ChordQuality quality) {
      return text(chordQualityButtonLabel(quality));
   }));
   out.set("positions", arrayOf(FRET_POSITION_NAMES, text));
   // How many of these are offered without advanced mode.
   out.set("basicScales", static_cast<int>(BASIC_SCALE_COUNT));
   out.set("basicQualities", static_cast<int>(BASIC_CHORD_QUALITY_COUNT));
   return out;
}

} // namespace

EMSCRIPTEN_BINDINGS(practice)
{
   emscripten::function("catalogue", &catalogue);
   emscripten::class_<Practice>("Practice")
      .constructor<const std::string&>()
      .function("saved", &Practice::saved)
      .function("theme", &Practice::theme)
      .function("setTheme", &Practice::setTheme)
      .function("choices", &Practice::choices)
      .function("choose", &Practice::choose)
      .function("preview", &Practice::preview)
      .function("start", &Practice::start)
      .function("changeInput", &Practice::changeInput)
      .function("hear", &Practice::hear)
      .function("level", &Practice::level)
      .function("cheat", &Practice::cheat)
      .function("state", &Practice::state)
      .function("tune", &Practice::tune);
}
