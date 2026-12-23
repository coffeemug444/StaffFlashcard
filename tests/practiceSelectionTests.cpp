#include "game/practiceSelection.hpp"
#include "music/chords.hpp"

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
      "chord_positions 0 8\nsharps 0\nflats 1\ntop_three 1\nintervals 2 11\n"
      "interval_positions 4\n";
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

TEST_CASE("there is a flag for every chord quality")
{
   CHECK(PracticeSelection{}.chord_qualities.size() == allChordQualities().size());
}

TEST_CASE("exercises follow the selection")
{
   PracticeSelection selection;
   for (const PracticeMode mode :
        {PracticeMode::SCALES, PracticeMode::POSITIONS, PracticeMode::STRINGS,
         PracticeMode::CHORDS, PracticeMode::FREEPLAY, PracticeMode::INTERVALS})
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

TEST_CASE("intervals are built from every root in the chosen positions")
{
   PracticeSelection selection;
   selection.mode = PracticeMode::INTERVALS;
   selection.intervals.at(2) = true;
   CHECK_FALSE(buildExercise(selection).has_value());
   selection.interval_positions.at(4) = true;
   selection.interval_positions.at(0) = true;
   CHECK(describeExercise(selection) == "Intervals m3 in I, V");

   const auto practice = std::get<ChordPractice>(buildExercise(selection).value());
   CHECK(practice.unit == "interval");
   std::set<std::string> names;
   for (const ChordSet& set : practice.sets)
   {
      names.insert(set.name);
      CHECK(set.name.ends_with(" minor 3rd"));
   }
   CHECK(names.size() == 12);
}
