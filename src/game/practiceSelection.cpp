#include "practiceSelection.hpp"

#include "bs_assert.hpp"
#include "music/chords.hpp"

#include <algorithm>
#include <istream>
#include <ostream>
#include <span>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace
{

constexpr std::size_t TOP_STRING_COUNT = 3;

int countSelected(std::span<const bool> flags)
{
   return static_cast<int>(std::ranges::count(flags, true));
}

// Fret positions are numbered from 1.
std::vector<int> selectedPositions(std::span<const bool> flags)
{
   std::vector<int> positions;
   for (std::size_t i = 0; i < flags.size(); ++i)
   {
      if (flags[i])
      {
         positions.push_back(static_cast<int>(i) + 1);
      }
   }
   return positions;
}

std::vector<NoteOctave> filterAccidentals(
   const PracticeSelection& selection,
   std::vector<NoteOctave> notes)
{
   std::erase_if(notes, [&](const NoteOctave& note) {
      switch (getModifier(note.note))
      {
      case NoteModifier::FLAT: return not selection.flats;
      case NoteModifier::NATURAL: return false;
      case NoteModifier::SHARP: return not selection.sharps;
      }
      std::unreachable();
   });
   return notes;
}

// The root as the scale spells it.
Note selectedRoot(const PracticeSelection& selection)
{
   return rootForKey(
      ROOT_NOTES.at(selection.root.value()), SCALES.at(selection.scale.value()).key);
}

std::string scaleName(const PracticeSelection& selection)
{
   return std::string{noteName(selectedRoot(selection))} + " "
      + std::string{SCALES.at(selection.scale.value()).name};
}

NotePractice buildScalePractice(const PracticeSelection& selection)
{
   const Note root = selectedRoot(selection);
   const Key key = SCALES.at(selection.scale.value()).key;
   return {
      .sets = {{
         .name = scaleName(selection),
         .notes = noteOctavesForKey(root, key),
      }},
      .key_signature = keySignatureForKey(root, key),
   };
}

NotePractice buildPositionPractice(const PracticeSelection& selection)
{
   NotePractice practice;
   for (const int position : selectedPositions(selection.positions))
   {
      practice.sets.push_back({
         .name = std::string{FRET_POSITION_NAMES.at(position - 1)},
         .notes = filterAccidentals(selection, noteOctavesForPosition(position)),
         .position = position,
      });
   }
   return practice;
}

NotePractice buildStringPractice(const PracticeSelection& selection)
{
   NotePractice practice;
   for (int string = 0; string < STRING_COUNT; ++string)
   {
      if (selection.strings.at(string))
      {
         practice.sets.push_back({
            .name = std::string{STRING_NAMES.at(string)},
            .notes = filterAccidentals(selection, noteOctavesForString(string)),
            .string = string,
         });
      }
   }
   return practice;
}

ChordPractice buildChordPractice(const PracticeSelection& selection)
{
   constexpr std::array<int, STRING_COUNT> ALL_STRINGS = {0, 1, 2, 3, 4, 5};
   std::span<const int> strings{ALL_STRINGS};
   if (selection.top_three_strings)
   {
      strings = strings.last(TOP_STRING_COUNT);
   }
   const std::vector<int> positions = selectedPositions(selection.chord_positions);

   ChordPractice practice;
   for (std::size_t i = 0; i < selection.chord_qualities.size(); ++i)
   {
      if (not selection.chord_qualities.at(i))
      {
         continue;
      }
      for (const Note root : ROOT_NOTES)
      {
         practice.sets.append_range(
            generateChordSets(root, allChordQualities()[i], positions, strings));
      }
   }
   return practice;
}

// The roots to ask intervals from: every natural note, and the others spelled
// with the accidentals that were chosen.
std::vector<Note> intervalRoots(const PracticeSelection& selection)
{
   std::vector<Note> roots;
   for (int tone = 0; tone < SEMITONES; ++tone)
   {
      const std::vector<Note> spellings = spellingsOfTone(tone);
      const bool has_natural = std::ranges::contains(spellings, NoteModifier::NATURAL, getModifier);
      for (const Note note : spellings)
      {
         const NoteModifier modifier = getModifier(note);
         if (has_natural ? modifier == NoteModifier::NATURAL
                         : (modifier == NoteModifier::SHARP and selection.sharps)
                              or (modifier == NoteModifier::FLAT and selection.flats))
         {
            roots.push_back(note);
         }
      }
   }
   return roots;
}

// The notes of the chosen strings, each with the chosen intervals above it on
// the next string. The high e string has none above it and is left out.
ChordPractice buildIntervalPractice(const PracticeSelection& selection)
{
   std::vector<int> strings;
   for (int string = 0; string < ROOT_STRING_COUNT; ++string)
   {
      if (selection.strings.at(string))
      {
         strings.push_back(string);
      }
   }
   ChordPractice practice{.sets = {}, .unit = "interval"};
   for (std::size_t i = 0; i < selection.intervals.size(); ++i)
   {
      if (not selection.intervals.at(i))
      {
         continue;
      }
      for (const Note root : intervalRoots(selection))
      {
         for (ChordSet& set : generateIntervalSets(root, INTERVALS.at(i), strings))
         {
            // A root that had to be respelled may be there already.
            const bool known = std::ranges::any_of(practice.sets, [&](const ChordSet& other) {
               return other.name == set.name and other.strings == set.strings;
            });
            if (not known)
            {
               practice.sets.push_back(std::move(set));
            }
         }
      }
   }
   return practice;
}

Freeplay buildFreeplay(const PracticeSelection& selection)
{
   return {
      .name = scaleName(selection),
      .key_signature =
         keySignatureForKey(selectedRoot(selection), SCALES.at(selection.scale.value()).key),
   };
}

std::string joinSelected(std::span<const bool> flags, auto label)
{
   std::string out;
   for (std::size_t i = 0; i < flags.size(); ++i)
   {
      if (flags[i])
      {
         out += (out.empty() ? "" : ", ") + std::string{label(i)};
      }
   }
   return out;
}

// The file has one "key value..." entry per line; lists hold selected indices.

// The mode a saved value stands for now.
PracticeMode offeredMode(std::size_t value)
{
   const auto mode = static_cast<PracticeMode>(value);
   return mode == PracticeMode::INTERVALS ? PracticeMode::STRINGS : mode;
}

void readFlags(std::istream& line, std::span<bool> flags)
{
   int index = 0;
   while (line >> index)
   {
      if (index >= 0 and std::cmp_less(index, flags.size()))
      {
         flags[static_cast<std::size_t>(index)] = true;
      }
   }
}

void readChoice(std::istream& line, std::size_t size, std::optional<std::size_t>& choice)
{
   int index = 0;
   while (not choice.has_value() and line >> index)
   {
      if (index >= 0 and std::cmp_less(index, size))
      {
         choice = static_cast<std::size_t>(index);
      }
   }
}

void writeFlags(std::ostream& out, std::string_view key, std::span<const bool> flags)
{
   out << key;
   for (std::size_t i = 0; i < flags.size(); ++i)
   {
      if (flags[i])
      {
         out << ' ' << i;
      }
   }
   out << '\n';
}

void writeChoice(std::ostream& out, std::string_view key, std::optional<std::size_t> choice)
{
   out << key;
   if (choice.has_value())
   {
      out << ' ' << *choice;
   }
   out << '\n';
}

} // namespace

PracticeSection sectionOf(PracticeMode mode)
{
   return mode == PracticeMode::PIECE or mode == PracticeMode::FREEPLAY
      ? PracticeSection::PLAY
      : PracticeSection::DRILL;
}

std::span<const PracticeMode> modesIn(PracticeSection section)
{
   static constexpr std::array DRILLS = {
      PracticeMode::SCALES, PracticeMode::POSITIONS, PracticeMode::STRINGS,
      PracticeMode::CHORDS};
   static constexpr std::array PLAY = {PracticeMode::PIECE, PracticeMode::FREEPLAY};
   if (section == PracticeSection::DRILL)
   {
      return DRILLS;
   }
   return PLAY;
}

void setMode(PracticeSelection& selection, PracticeMode mode)
{
   selection.mode = mode;
   selection.last_modes.at(static_cast<std::size_t>(sectionOf(mode))) = mode;
}

bool isQualityAvailable(const PracticeSelection& selection, std::size_t quality)
{
   const auto qualities = allChordQualities();
   bs_assert(quality < qualities.size(), "Chord quality out of range");
   return not selection.top_three_strings
      or std::cmp_less_equal(chordToneCount(qualities[quality]), TOP_STRING_COUNT);
}

bool hasIntervals(const PracticeSelection& selection)
{
   return std::ranges::contains(selection.intervals, true);
}

bool isIntervalAvailable(const PracticeSelection& selection, std::size_t interval)
{
   if (INTERVALS.at(interval).degree.semitones != 1)
   {
      return true;
   }
   PracticeSelection alone = selection;
   alone.intervals = {};
   alone.intervals.at(interval) = true;
   return not buildIntervalPractice(alone).sets.empty();
}

bool isStringAvailable(const PracticeSelection& selection, std::size_t string)
{
   bs_assert(string < selection.strings.size(), "String out of range");
   return std::cmp_less(string, ROOT_STRING_COUNT) or not hasIntervals(selection);
}

void removeUnavailableChoices(PracticeSelection& selection)
{
   for (std::size_t i = 0; i < selection.chord_qualities.size(); ++i)
   {
      if (not isQualityAvailable(selection, i))
      {
         selection.chord_qualities.at(i) = false;
      }
   }
   // The intervals first: whether a string is available depends on them.
   for (std::size_t i = 0; i < selection.intervals.size(); ++i)
   {
      if (not isIntervalAvailable(selection, i))
      {
         selection.intervals.at(i) = false;
      }
   }
   for (std::size_t i = 0; i < selection.strings.size(); ++i)
   {
      if (not isStringAvailable(selection, i))
      {
         selection.strings.at(i) = false;
      }
   }
}

void removeAdvancedChoices(PracticeSelection& selection)
{
   if (selection.scale.has_value() and *selection.scale >= BASIC_SCALE_COUNT)
   {
      selection.scale.reset();
   }
   for (std::size_t i = BASIC_CHORD_QUALITY_COUNT; i < selection.chord_qualities.size(); ++i)
   {
      selection.chord_qualities.at(i) = false;
   }
}

int selectionCount(const PracticeSelection& selection)
{
   switch (selection.mode)
   {
   case PracticeMode::SCALES:
   case PracticeMode::FREEPLAY:
      return selection.root.has_value() and selection.scale.has_value() ? 1 : 0;
   case PracticeMode::POSITIONS:
      return countSelected(selection.positions);
   case PracticeMode::STRINGS:
   case PracticeMode::INTERVALS:
   {
      if (not hasIntervals(selection))
      {
         return countSelected(selection.strings);
      }
      // Only the strings that have an interval to play count: the high e
      // string never does, and a minor 2nd fits in few places.
      std::array<bool, STRING_COUNT> used{};
      for (const ChordSet& set : buildIntervalPractice(selection).sets)
      {
         used.at(set.strings.front()) = true;
      }
      return countSelected(used);
   }
   case PracticeMode::CHORDS:
      return countSelected(selection.chord_qualities)
         * countSelected(selection.chord_positions);
   case PracticeMode::PIECE:
      return selection.piece.empty() ? 0 : 1;
   }
   std::unreachable();
}

std::optional<Exercise> buildExercise(const PracticeSelection& selection)
{
   if (selectionCount(selection) == 0)
   {
      return std::nullopt;
   }
   switch (selection.mode)
   {
   case PracticeMode::SCALES: return buildScalePractice(selection);
   case PracticeMode::POSITIONS: return buildPositionPractice(selection);
   case PracticeMode::STRINGS:
   case PracticeMode::INTERVALS:
      if (hasIntervals(selection))
      {
         return buildIntervalPractice(selection);
      }
      return buildStringPractice(selection);
   case PracticeMode::FREEPLAY: return buildFreeplay(selection);
   case PracticeMode::CHORDS:
   {
      ChordPractice practice = buildChordPractice(selection);
      if (practice.sets.empty())
      {
         return std::nullopt;
      }
      return practice;
   }
   case PracticeMode::PIECE: return std::nullopt;
   }
   std::unreachable();
}

std::string describeExercise(const PracticeSelection& selection)
{
   if (selectionCount(selection) == 0)
   {
      return "";
   }
   const auto position_name = [](std::size_t i) { return FRET_POSITION_NAMES.at(i); };
   const auto string_name = [](std::size_t i) { return STRING_NAMES.at(i); };
   const auto quality_name = [](std::size_t i) {
      return chordQualityButtonLabel(allChordQualities()[i]);
   };
   const std::string accidentals = std::string{selection.sharps ? " + sharps" : ""}
      + (selection.flats ? " + flats" : "");
   switch (selection.mode)
   {
   case PracticeMode::SCALES:
   case PracticeMode::FREEPLAY:
      return scaleName(selection);
   case PracticeMode::POSITIONS:
      return "Positions " + joinSelected(selection.positions, position_name) + accidentals;
   case PracticeMode::STRINGS:
   case PracticeMode::INTERVALS:
      return "Strings " + joinSelected(selection.strings, string_name) + accidentals
         + (hasIntervals(selection)
               ? " with "
                    + joinSelected(
                       selection.intervals,
                       [](std::size_t i) { return INTERVALS.at(i).short_label; })
               : "");
   case PracticeMode::CHORDS:
      return joinSelected(selection.chord_qualities, quality_name) + " chords in "
         + joinSelected(selection.chord_positions, position_name)
         + (selection.top_three_strings ? ", top 3 strings" : "");
   case PracticeMode::PIECE:
      return "Piece " + selection.piece;
   }
   std::unreachable();
}

PracticeSelection readSelection(std::istream& in)
{
   PracticeSelection selection;
   std::string text;
   while (std::getline(in, text))
   {
      std::istringstream line{text};
      std::string key;
      line >> key;
      if (key == "mode")
      {
         std::optional<std::size_t> mode;
         readChoice(line, PRACTICE_MODE_COUNT, mode);
         if (mode.has_value())
         {
            setMode(selection, offeredMode(*mode));
         }
      }
      else if (key == "last_modes")
      {
         for (std::size_t value = 0; line >> value;)
         {
            if (value < PRACTICE_MODE_COUNT)
            {
               const PracticeMode mode = offeredMode(value);
               selection.last_modes.at(static_cast<std::size_t>(sectionOf(mode))) = mode;
            }
         }
      }
      else if (key == "roots") { readChoice(line, ROOT_NOTES.size(), selection.root); }
      else if (key == "scales") { readChoice(line, SCALES.size(), selection.scale); }
      else if (key == "positions") { readFlags(line, selection.positions); }
      else if (key == "strings") { readFlags(line, selection.strings); }
      else if (key == "qualities") { readFlags(line, selection.chord_qualities); }
      else if (key == "chord_positions") { readFlags(line, selection.chord_positions); }
      else if (key == "intervals") { readFlags(line, selection.intervals); }
      else if (key == "sharps") { line >> selection.sharps; }
      else if (key == "flats") { line >> selection.flats; }
      else if (key == "top_three") { line >> selection.top_three_strings; }
      else if (key == "piece")
      {
         // The rest of the line: file names may contain spaces.
         std::getline(line >> std::ws, selection.piece);
      }
   }
   removeUnavailableChoices(selection);
   return selection;
}

void writeSelection(std::ostream& out, const PracticeSelection& selection)
{
   out << "mode " << static_cast<int>(selection.mode) << '\n';
   writeChoice(out, "roots", selection.root);
   writeChoice(out, "scales", selection.scale);
   writeFlags(out, "positions", selection.positions);
   writeFlags(out, "strings", selection.strings);
   writeFlags(out, "qualities", selection.chord_qualities);
   writeFlags(out, "chord_positions", selection.chord_positions);
   out << "sharps " << selection.sharps << '\n';
   out << "flats " << selection.flats << '\n';
   out << "top_three " << selection.top_three_strings << '\n';
   writeFlags(out, "intervals", selection.intervals);
   out << "last_modes";
   for (const PracticeMode mode : selection.last_modes)
   {
      out << ' ' << static_cast<int>(mode);
   }
   out << '\n';
   if (not selection.piece.empty() and not selection.piece.contains('\n'))
   {
      out << "piece " << selection.piece << '\n';
   }
}
