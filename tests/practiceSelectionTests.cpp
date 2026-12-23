#include "game/practiceSelection.hpp"
#include "music/chords.hpp"

#include <algorithm>
#include <doctest/doctest.h>

#include <set>
#include <sstream>

namespace
{

PracticeSelection parse(const std::string& text)
{
   std::istringstream in{text};
   return readSelection(in);
}

std::string serialise(const PracticeSelection& selection)
{
   std::ostringstream out;
   writeSelection(out, selection);
   return out.str();
}

} // namespace

TEST_CASE("the saved selection format is stable")
{
   // Files from before the sections had no last line.
   const std::string old =
      "mode 3\nroots 2\nscales 1\npositions 0 7\nstrings\nqualities 0 2\n"
      "chord_positions 0 8\nsharps 0\nflats 1\ntop_three 1\nintervals 2 7\n";
   const std::string saved = old + "last_modes 3 6\n";
   CHECK(parse(old) == parse(saved));
   const PracticeSelection selection = parse(saved);
   CHECK(selection.mode == PracticeMode::CHORDS);
   CHECK(selection.root == 2);
   CHECK(selection.positions.at(7));
   CHECK(selection.flats);
   CHECK(serialise(selection) == saved);
}

TEST_CASE("missing and malformed selections fall back to defaults")
{
   CHECK(parse("") == PracticeSelection{});
   CHECK(parse("mode 9\nroots -1 99\nscales x\npositions 42\nnonsense 1\n\n")
         == PracticeSelection{});
}

TEST_CASE("intervals that are no longer offered are dropped from saved selections")
{
   // The list once went up to the octave, index 11.
   const PracticeSelection selection = parse("mode 5\nintervals 2 9 11\ninterval_positions 4\n");
   CHECK(selection.intervals.at(2));
   CHECK(std::ranges::count(selection.intervals, true) == 1);
}

TEST_CASE("top three strings excludes seventh chords")
{
   PracticeSelection selection = parse("mode 3\nqualities 0 4\nchord_positions 0\ntop_three 1\n");
   CHECK(selection.chord_qualities.at(0));
   CHECK_FALSE(selection.chord_qualities.at(4));
   CHECK_FALSE(isQualityAvailable(selection, 4));
   const auto practice = std::get<ChordPractice>(buildExercise(selection).value());
   for (const ChordSet& set : practice.sets)
   {
      CHECK(set.detail == "I - 3-2-1");
   }
}

TEST_CASE("without advanced mode only the basic scales and chords stay chosen")
{
   // What is basic comes first in both lists.
   CHECK(SCALES.at(BASIC_SCALE_COUNT - 1).key == Key::MINOR_PENTATONIC);
   CHECK(SCALES.at(BASIC_SCALE_COUNT).key == Key::HARMONIC_MINOR);
   CHECK(allChordQualities()[BASIC_CHORD_QUALITY_COUNT - 1] == ChordQuality::MINOR);
   CHECK(allChordQualities()[BASIC_CHORD_QUALITY_COUNT] == ChordQuality::DIMINISHED);

   PracticeSelection selection = parse("mode 3\nroots 0\nscales 6\nqualities 1 2 8\n");
   removeAdvancedChoices(selection);
   CHECK_FALSE(selection.scale.has_value());
   CHECK(selection.root == 0);
   CHECK(selection.chord_qualities == std::array<bool, 9>{false, true});

   selection = parse("roots 0\nscales 3\n");
   removeAdvancedChoices(selection);
   CHECK(selection.scale == 3);
}

TEST_CASE("there is a flag for every chord quality")
{
   CHECK(PracticeSelection{}.chord_qualities.size() == allChordQualities().size());
}

TEST_CASE("exercises follow the selection")
{
   PracticeSelection selection;
   for (const PracticeMode mode :
        {PracticeMode::SCALES, PracticeMode::POSITIONS, PracticeMode::STRINGS,
         PracticeMode::CHORDS, PracticeMode::FREEPLAY})
   {
      selection.mode = mode;
      CHECK(selectionCount(selection) == 0);
      CHECK_FALSE(buildExercise(selection).has_value());
   }

   selection.mode = PracticeMode::FREEPLAY;
   selection.root = 3;
   CHECK_FALSE(buildExercise(selection).has_value());
   selection.scale = 0;
   const auto freeplay = std::get<Freeplay>(buildExercise(selection).value());
   CHECK(freeplay.name == "Eb major");
   CHECK(freeplay.key_signature.positions.size() == 3);

   selection.mode = PracticeMode::SCALES;
   const auto scale = std::get<NotePractice>(buildExercise(selection).value());
   CHECK(scale.key_signature.value().positions.size() == 3);
   selection.root = 1;
   selection.scale = 8; // Lydian
   CHECK(describeExercise(selection) == "Db Lydian");
   CHECK(std::get<NotePractice>(buildExercise(selection).value()).sets.front().name
         == "Db Lydian");
   selection.root = 3;
   selection.scale = 0;

   selection.mode = PracticeMode::POSITIONS;
   selection.positions.at(7) = true;
   const auto naturals = std::get<NotePractice>(buildExercise(selection).value());
   CHECK(naturals.sets.front().name == "VIII");
   CHECK(naturals.sets.front().position == 8);
   for (const NoteOctave& note : naturals.sets.front().notes)
   {
      CHECK(getModifier(note.note) == NoteModifier::NATURAL);
   }
   selection.sharps = true;
   const auto with_sharps = std::get<NotePractice>(buildExercise(selection).value());
   CHECK(with_sharps.sets.front().notes.size() > naturals.sets.front().notes.size());

   selection.mode = PracticeMode::STRINGS;
   selection.strings.fill(true);
   CHECK(std::get<NotePractice>(buildExercise(selection).value()).sets.size() == 6);
}

TEST_CASE("exercises are described by everything that affects their difficulty")
{
   PracticeSelection selection;
   CHECK(describeExercise(selection).empty());
   selection.root = 3;
   selection.scale = 0;
   CHECK(describeExercise(selection) == "Eb major");

   selection.mode = PracticeMode::STRINGS;
   selection.strings = {true, true};
   selection.sharps = true;
   CHECK(describeExercise(selection) == "Strings E, A + sharps");

   selection.mode = PracticeMode::CHORDS;
   selection.chord_qualities.at(0) = true;
   selection.chord_positions.at(4) = true;
   selection.top_three_strings = true;
   CHECK(describeExercise(selection) == "Major chords in V, top 3 strings");
}

TEST_CASE("strings are practised with a second note once an interval is chosen")
{
   PracticeSelection selection;
   selection.mode = PracticeMode::STRINGS;
   selection.intervals.at(2) = true;
   CHECK_FALSE(buildExercise(selection).has_value());
   selection.strings.at(2) = true;
   selection.strings.at(5) = true;
   CHECK(describeExercise(selection) == "Strings D, e with m3");
   // The high e string has no string above it.
   CHECK(selectionCount(selection) == 1);

   const auto roots = [](const PracticeSelection& chosen) {
      const auto practice = std::get<ChordPractice>(buildExercise(chosen).value());
      CHECK(practice.unit == "interval");
      std::set<std::string> names;
      for (const ChordSet& set : practice.sets)
      {
         CHECK(set.detail == "Root on the D string");
         CHECK(set.strings == std::vector{2, 3});
         CHECK(set.name.ends_with(" minor 3rd"));
         names.insert(set.name.substr(0, set.name.find(' ')));
      }
      CHECK(names.size() == practice.sets.size());
      return names;
   };
   CHECK(roots(selection) == std::set<std::string>{"A", "B", "C", "D", "E", "F", "G"});
   selection.sharps = true;
   // All but D#: its minor 3rd is below the open G string.
   CHECK(roots(selection).size() == 11);
   CHECK(roots(selection).contains("F#"));
   selection.flats = true;
   // Both spellings, except where one would need a double flat or sharp.
   CHECK(roots(selection).contains("Ab"));
   CHECK(roots(selection).contains("G#"));
   CHECK_FALSE(roots(selection).contains("Gb"));

   // Without an interval the strings are single notes, as before.
   selection.intervals = {};
   CHECK(selectionCount(selection) == 2);
   CHECK(std::holds_alternative<NotePractice>(buildExercise(selection).value()));
   CHECK(describeExercise(selection) == "Strings D, e + sharps + flats");
}

TEST_CASE("a minor 2nd alone has no place on the low E string")
{
   PracticeSelection selection;
   selection.mode = PracticeMode::STRINGS;
   selection.intervals.at(0) = true;
   selection.strings.at(0) = true;
   CHECK(selectionCount(selection) == 0);
   CHECK_FALSE(buildExercise(selection).has_value());
   selection.strings.at(3) = true;
   CHECK(selectionCount(selection) == 1);
}

TEST_CASE("the high e string and the minor 2nd are only offered where they can be played")
{
   PracticeSelection selection;
   selection.mode = PracticeMode::STRINGS;
   selection.strings.at(5) = true;
   CHECK(isStringAvailable(selection, 5));
   // Without the G string there is no minor 2nd from a natural root.
   CHECK_FALSE(isIntervalAvailable(selection, 0));
   CHECK(isIntervalAvailable(selection, 1));
   selection.strings.at(1) = true;
   CHECK_FALSE(isIntervalAvailable(selection, 0));
   selection.sharps = true; // C# on the A string, with the open D string
   CHECK(isIntervalAvailable(selection, 0));
   selection.sharps = false;
   selection.strings.at(3) = true;
   CHECK(isIntervalAvailable(selection, 0));

   selection.intervals.at(0) = true;
   CHECK_FALSE(isStringAvailable(selection, 5));
   CHECK(isStringAvailable(selection, 4));
   removeUnavailableChoices(selection);
   CHECK_FALSE(selection.strings.at(5));
   CHECK(selection.intervals.at(0));

   // Without the G string the minor 2nd goes, and the high e string is back.
   selection.strings.at(3) = false;
   removeUnavailableChoices(selection);
   CHECK_FALSE(selection.intervals.at(0));
   CHECK(isStringAvailable(selection, 5));
}

TEST_CASE("the old intervals mode is read as strings")
{
   const PracticeSelection selection =
      parse("mode 5\nintervals 2\ninterval_positions 4\nlast_modes 5 6\n");
   CHECK(selection.mode == PracticeMode::STRINGS);
   CHECK(selection.last_modes == std::array{PracticeMode::STRINGS, PracticeMode::PIECE});
   CHECK(serialise(selection).find("interval_positions") == std::string::npos);
}

