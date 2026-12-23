#include "chords.hpp"

#include "bs_assert.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>

namespace
{

// Letters are indexed A, B, C, D, E, F, G to match the Note enum ordering.
constexpr std::array<int, 7> NATURAL_TONES = {0, 2, 3, 5, 7, 8, 10};

struct ChordDegree
{
   int letter_offset;
   int semitone;
};

constexpr std::array<ChordDegree, 3> MAJOR_DEGREES = {{{0, 0}, {2, 4}, {4, 7}}};
constexpr std::array<ChordDegree, 3> MINOR_DEGREES = {{{0, 0}, {2, 3}, {4, 7}}};
constexpr std::array<ChordDegree, 3> DIMINISHED_DEGREES = {{{0, 0}, {2, 3}, {4, 6}}};
constexpr std::array<ChordDegree, 3> AUGMENTED_DEGREES = {{{0, 0}, {2, 4}, {4, 8}}};
constexpr std::array<ChordDegree, 4> DOMINANT_SEVENTH_DEGREES = {
   {{0, 0}, {2, 4}, {4, 7}, {6, 10}}};
constexpr std::array<ChordDegree, 4> MAJOR_SEVENTH_DEGREES = {
   {{0, 0}, {2, 4}, {4, 7}, {6, 11}}};
constexpr std::array<ChordDegree, 4> MINOR_SEVENTH_DEGREES = {
   {{0, 0}, {2, 3}, {4, 7}, {6, 10}}};
constexpr std::array<ChordDegree, 4> HALF_DIMINISHED_SEVENTH_DEGREES = {
   {{0, 0}, {2, 3}, {4, 6}, {6, 10}}};
constexpr std::array<ChordDegree, 4> DIMINISHED_SEVENTH_DEGREES = {
   {{0, 0}, {2, 3}, {4, 6}, {6, 9}}};

constexpr std::array<ChordQuality, 9> CHORD_QUALITIES = {
   ChordQuality::MAJOR,
   ChordQuality::MINOR,
   ChordQuality::DIMINISHED,
   ChordQuality::AUGMENTED,
   ChordQuality::DOMINANT_SEVENTH,
   ChordQuality::MAJOR_SEVENTH,
   ChordQuality::MINOR_SEVENTH,
   ChordQuality::HALF_DIMINISHED_SEVENTH,
   ChordQuality::DIMINISHED_SEVENTH,
};

std::span<const ChordDegree> degreesFor(ChordQuality quality)
{
   switch (quality)
   {
   case ChordQuality::MAJOR: return MAJOR_DEGREES;
   case ChordQuality::MINOR: return MINOR_DEGREES;
   case ChordQuality::DIMINISHED: return DIMINISHED_DEGREES;
   case ChordQuality::AUGMENTED: return AUGMENTED_DEGREES;
   case ChordQuality::DOMINANT_SEVENTH: return DOMINANT_SEVENTH_DEGREES;
   case ChordQuality::MAJOR_SEVENTH: return MAJOR_SEVENTH_DEGREES;
   case ChordQuality::MINOR_SEVENTH: return MINOR_SEVENTH_DEGREES;
   case ChordQuality::HALF_DIMINISHED_SEVENTH:
      return HALF_DIMINISHED_SEVENTH_DEGREES;
   case ChordQuality::DIMINISHED_SEVENTH: return DIMINISHED_SEVENTH_DEGREES;
   }
   std::unreachable();
}

int letterIndex(Note note)
{
   return static_cast<int>(note) / 3;
}

Note noteFromLetterAndModifier(int letter, int modifier)
{
   bs_assert(modifier >= -1 && modifier <= 1);
   return static_cast<Note>((letter * 3) + modifier + 1);
}

// Preferred root spellings, one per pitch class (same as the existing scale
// root buttons). Candidate ordering starts here and falls back to enharmonic
// spellings in the Note enum when a degree would need a double accidental.
constexpr std::array<int, 12> PREFERRED_ROOT_TONES = {
   2, 2, 3, 4, 4, 5, 5, 6, 0, 0, 1, 1};
constexpr std::array<int, 12> PREFERRED_ROOT_MODIFIERS = {
   0, 1, 0, -1, 0, 0, 1, 0, -1, 0, -1, 0};

std::array<Note, 12> preferredRoots()
{
   std::array<Note, 12> out{};
   for (std::size_t i = 0; i < out.size(); ++i)
   {
      out.at(i) = noteFromLetterAndModifier(
         PREFERRED_ROOT_TONES.at(i),
         PREFERRED_ROOT_MODIFIERS.at(i));
   }
   return out;
}

std::vector<Note> rootCandidates(Note root)
{
   const int root_tone = toneIndex(root);
   std::vector<Note> candidates;

   const auto preferred_roots = preferredRoots();
   for (const Note candidate : preferred_roots)
   {
      if (toneIndex(candidate) == root_tone)
      {
         candidates.push_back(candidate);
      }
   }

   for (int note = 0; note < 21; ++note)
   {
      const Note candidate = static_cast<Note>(note);
      if (
         toneIndex(candidate) == root_tone
         and not std::ranges::contains(candidates, candidate))
      {
         candidates.push_back(candidate);
      }
   }
   return candidates;
}

bool canSpellQuality(Note root, ChordQuality quality)
{
   const int root_letter = letterIndex(root);
   const int root_tone = toneIndex(root);
   for (const ChordDegree& degree : degreesFor(quality))
   {
      const int letter = (root_letter + degree.letter_offset) % 7;
      const int target_tone = (root_tone + degree.semitone) % 12;
      const int accidental =
         (target_tone - NATURAL_TONES.at(static_cast<std::size_t>(letter)) + 12) % 12;
      if (accidental != 0 and accidental != 1 and accidental != 11)
      {
         return false;
      }
   }
   return true;
}

struct FretChoice
{
   int fret;
   std::size_t tone_index;
};

void collectCombinations(
   const std::vector<int>& available,
   std::size_t count,
   std::size_t start,
   std::vector<int>& current,
   std::vector<std::vector<int>>& out)
{
   if (current.size() == count)
   {
      out.push_back(current);
      return;
   }
   const std::size_t remaining = count - current.size();
   for (std::size_t i = start; i + remaining <= available.size(); ++i)
   {
      current.push_back(available.at(i));
      collectCombinations(available, count, i + 1, current, out);
      current.pop_back();
   }
}

std::string stringCombinationLabel(const std::vector<int>& strings)
{
   std::string label;
   for (std::size_t i = 0; i < strings.size(); ++i)
   {
      if (i > 0)
      {
         label += "-";
      }
      // Internal index 0 is the low E string, conventionally string 6.
      label += std::to_string(6 - strings.at(i));
   }
   return label;
}

void assignFrets(
   const std::vector<int>& strings,
   const std::vector<std::vector<FretChoice>>& choices,
   std::size_t index,
   std::vector<FretChoice>& selected,
   std::vector<bool>& tone_used,
   const std::vector<Note>& chord_notes,
   std::vector<Chord>& out)
{
   if (index == strings.size())
   {
      Chord chord;
      for (std::size_t i = 0; i < strings.size(); ++i)
      {
         const int string = strings.at(i);
         const FretChoice& choice = selected.at(i);
         chord.notes.push_back(
            noteAtStringFret(string, choice.fret, chord_notes.at(choice.tone_index)));
         chord.frets.push_back(choice.fret);
         chord.strings.push_back(string);
      }
      for (const NoteOctave& note : chord.notes)
      {
         const int staff_position = mapNoteToStaffIndex(note);
         if (staff_position < 0 or staff_position > MAX_STAFF_POSITION)
         {
            return;
         }
      }
      out.push_back(std::move(chord));
      return;
   }

   for (const FretChoice& choice : choices.at(index))
   {
      if (tone_used.at(choice.tone_index))
      {
         continue;
      }
      tone_used.at(choice.tone_index) = true;
      selected.push_back(choice);
      assignFrets(
         strings,
         choices,
         index + 1,
         selected,
         tone_used,
         chord_notes,
         out);
      selected.pop_back();
      tone_used.at(choice.tone_index) = false;
   }
}

} // namespace

std::span<const ChordQuality> allChordQualities()
{
   return CHORD_QUALITIES;
}

const char* chordQualityButtonLabel(ChordQuality quality)
{
   switch (quality)
   {
   case ChordQuality::MAJOR: return "Major";
   case ChordQuality::MINOR: return "Minor";
   case ChordQuality::DIMINISHED: return "Dim";
   case ChordQuality::AUGMENTED: return "Aug";
   case ChordQuality::DOMINANT_SEVENTH: return "Dom 7";
   case ChordQuality::MAJOR_SEVENTH: return "Maj 7";
   case ChordQuality::MINOR_SEVENTH: return "Min 7";
   case ChordQuality::HALF_DIMINISHED_SEVENTH: return "Half-dim 7";
   case ChordQuality::DIMINISHED_SEVENTH: return "Dim 7";
   }
   std::unreachable();
}

const char* chordQualityName(ChordQuality quality)
{
   switch (quality)
   {
   case ChordQuality::MAJOR: return "major";
   case ChordQuality::MINOR: return "minor";
   case ChordQuality::DIMINISHED: return "diminished";
   case ChordQuality::AUGMENTED: return "augmented";
   case ChordQuality::DOMINANT_SEVENTH: return "dominant 7th";
   case ChordQuality::MAJOR_SEVENTH: return "major 7th";
   case ChordQuality::MINOR_SEVENTH: return "minor 7th";
   case ChordQuality::HALF_DIMINISHED_SEVENTH: return "half-diminished 7th";
   case ChordQuality::DIMINISHED_SEVENTH: return "diminished 7th";
   }
   std::unreachable();
}

int chordToneCount(ChordQuality quality)
{
   return static_cast<int>(degreesFor(quality).size());
}

Note spellChordRoot(Note root, ChordQuality quality)
{
   for (const Note candidate : rootCandidates(root))
   {
      if (canSpellQuality(candidate, quality))
      {
         return candidate;
      }
   }
   bs_assert(false);
   return root;
}

std::vector<Note> spellChord(Note root, ChordQuality quality)
{
   const Note spelled_root = spellChordRoot(root, quality);
   const int root_letter = letterIndex(spelled_root);
   const int root_tone = toneIndex(spelled_root);

   std::vector<Note> notes;
   for (const ChordDegree& degree : degreesFor(quality))
   {
      const int letter = (root_letter + degree.letter_offset) % 7;
      const int target_tone = (root_tone + degree.semitone) % 12;
      const int accidental =
         (target_tone - NATURAL_TONES.at(static_cast<std::size_t>(letter)) + 12) % 12;
      int modifier = 0;
      if (accidental == 1)
      {
         modifier = 1;
      }
      else if (accidental == 11)
      {
         modifier = -1;
      }
      else
      {
         bs_assert(accidental == 0);
      }
      notes.push_back(noteFromLetterAndModifier(letter, modifier));
   }
   return notes;
}

std::vector<NoteSet> generateChordSets(
   Note root,
   ChordQuality quality,
   std::span<const int> positions,
   std::span<const int> strings)
{
   const Note spelled_root = spellChordRoot(root, quality);
   const std::vector<Note> chord_notes = spellChord(spelled_root, quality);
   const int tone_count = static_cast<int>(chord_notes.size());

   std::vector<int> unique_strings{strings.begin(), strings.end()};
   std::ranges::sort(unique_strings);
   unique_strings.erase(
      std::unique(unique_strings.begin(), unique_strings.end()),
      unique_strings.end());
   unique_strings.erase(
      std::remove_if(unique_strings.begin(), unique_strings.end(), [](int string) {
         return string < 0 or string >= 6;
      }),
      unique_strings.end());

   if (static_cast<int>(unique_strings.size()) < tone_count)
   {
      return {};
   }

   std::vector<std::vector<int>> string_combinations;
   std::vector<int> current_strings;
   collectCombinations(
      unique_strings,
      static_cast<std::size_t>(tone_count),
      0,
      current_strings,
      string_combinations);

   const std::string chord_name =
      format_as(spelled_root) + " " + chordQualityName(quality);

   std::vector<NoteSet> result;
   for (const int position : positions)
   {
      if (position < 1 or position > 9)
      {
         continue;
      }

      std::vector<int> frets;
      if (position == 1)
      {
         frets.push_back(0);
      }
      for (int fret = position; fret < position + 4; ++fret)
      {
         frets.push_back(fret);
      }

      for (const std::vector<int>& string_set : string_combinations)
      {
         std::vector<std::vector<FretChoice>> choices;
         choices.reserve(string_set.size());
         bool all_strings_have_choices = true;

         for (const int string : string_set)
         {
            std::vector<FretChoice> string_choices;
            const int open_index = openStringNoteIndex(string);
            for (const int fret : frets)
            {
               // openStringNoteIndex() uses E = 0, while toneIndex() uses A = 0.
               const int pitch_class =
                  (((open_index + fret + 7) % 12) + 12) % 12;
               for (std::size_t tone = 0; tone < chord_notes.size(); ++tone)
               {
                  if (toneIndex(chord_notes.at(tone)) == pitch_class)
                  {
                     string_choices.push_back({fret, tone});
                     break;
                  }
               }
            }
            if (string_choices.empty())
            {
               all_strings_have_choices = false;
               break;
            }
            choices.push_back(std::move(string_choices));
         }

         if (not all_strings_have_choices)
         {
            continue;
         }

         std::vector<Chord> chords;
         std::vector<FretChoice> selected;
         std::vector<bool> tone_used(chord_notes.size(), false);
         assignFrets(
            string_set,
            choices,
            0,
            selected,
            tone_used,
            chord_notes,
            chords);

         if (chords.empty())
         {
            continue;
         }

         NoteSet set;
         set.name = chord_name;
         set.detail = std::string{FRET_POSITION_NAMES.at(static_cast<std::size_t>(position - 1))}
            + " - " + stringCombinationLabel(string_set);
         set.chords = std::move(chords);
         result.push_back(std::move(set));
      }
   }

   return result;
}
