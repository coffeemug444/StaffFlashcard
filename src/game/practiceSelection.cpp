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

ChordPractice buildIntervalPractice(const PracticeSelection& selection)
{
   const std::vector<int> positions = selectedPositions(selection.interval_positions);
   ChordPractice practice{.sets = {}, .unit = "interval"};
   for (std::size_t i = 0; i < selection.intervals.size(); ++i)
   {
      if (not selection.intervals.at(i))
      {
         continue;
      }
      for (const Note root : ROOT_NOTES)
      {
         practice.sets.append_range(generateIntervalSets(root, INTERVALS.at(i), positions));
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
      PracticeMode::CHORDS, PracticeMode::INTERVALS};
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

void removeUnavailableQualities(PracticeSelection& selection)
{
   for (std::size_t i = 0; i < selection.chord_qualities.size(); ++i)
   {
      if (not isQualityAvailable(selection, i))
      {
         selection.chord_qualities.at(i) = false;
      }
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
      return countSelected(selection.strings);
   case PracticeMode::CHORDS:
      return countSelected(selection.chord_qualities)
         * countSelected(selection.chord_positions);
   case PracticeMode::INTERVALS:
      return countSelected(selection.intervals)
         * countSelected(selection.interval_positions);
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
   case PracticeMode::STRINGS: return buildStringPractice(selection);
   case PracticeMode::FREEPLAY: return buildFreeplay(selection);
   case PracticeMode::CHORDS:
   case PracticeMode::INTERVALS:
   {
      ChordPractice practice = selection.mode == PracticeMode::CHORDS
         ? buildChordPractice(selection)
         : buildIntervalPractice(selection);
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
      return "Strings " + joinSelected(selection.strings, string_name) + accidentals;
   case PracticeMode::CHORDS:
      return joinSelected(selection.chord_qualities, quality_name) + " chords in "
         + joinSelected(selection.chord_positions, position_name)
         + (selection.top_three_strings ? ", top 3 strings" : "");
   case PracticeMode::INTERVALS:
      return "Intervals "
         + joinSelected(
            selection.intervals, [](std::size_t i) { return INTERVALS.at(i).short_label; })
         + " in " + joinSelected(selection.interval_positions, position_name);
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
            setMode(selection, static_cast<PracticeMode>(*mode));
         }
      }
      else if (key == "last_modes")
      {
         for (std::size_t value = 0; line >> value;)
         {
            if (value < PRACTICE_MODE_COUNT)
            {
               const auto mode = static_cast<PracticeMode>(value);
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
      else if (key == "interval_positions") { readFlags(line, selection.interval_positions); }
      else if (key == "sharps") { line >> selection.sharps; }
      else if (key == "flats") { line >> selection.flats; }
      else if (key == "top_three") { line >> selection.top_three_strings; }
      else if (key == "piece")
      {
         // The rest of the line: file names may contain spaces.
         std::getline(line >> std::ws, selection.piece);
      }
   }
   removeUnavailableQualities(selection);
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
   writeFlags(out, "interval_positions", selection.interval_positions);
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
