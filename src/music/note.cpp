#include "note.hpp"

#include "bs_assert.hpp"

#include <algorithm>

namespace
{

constexpr std::array<std::string_view, NOTE_COUNT> NOTE_NAMES = {
   "Ab", "A", "A#", "Bb", "B", "B#", "Cb", "C", "C#", "Db", "D",
   "D#", "Eb", "E", "E#", "Fb", "F", "F#", "Gb", "G", "G#"};

// Both tables are indexed by letter, A..G.
constexpr std::array<int, LETTER_COUNT> NATURAL_TONES = {0, 2, 3, 5, 7, 8, 10};
constexpr std::array<int, LETTER_COUNT> NATURAL_STAFF_OFFSETS = {3, 4, 5, 6, 0, 1, 2};

constexpr std::array<Note, SEMITONES> CHROMATIC_NOTES = {
   Note::A, Note::As, Note::B, Note::C, Note::Cs, Note::D,
   Note::Ds, Note::E, Note::F, Note::Fs, Note::G, Note::Gs};

// Semitones from the start of the note's octave (its E). Eb is -1 and Ds is 11.
int octaveOffset(Note note)
{
   const int natural = (NATURAL_TONES.at(letterIndex(note)) + 5) % SEMITONES;
   return natural + static_cast<int>(getModifier(note));
}

} // namespace

std::string_view noteName(Note note)
{
   return NOTE_NAMES.at(static_cast<std::size_t>(note));
}

std::string pitchName(NoteOctave note)
{
   const int letter = letterIndex(note.note);
   const bool above_c = letter == letterIndex(Note::C) or letter == letterIndex(Note::D);
   return std::string{noteName(note.note)} + std::to_string(note.octave + (above_c ? 3 : 2));
}

std::optional<NoteOctave> parsePitchName(std::string_view name)
{
   for (int value = 0; value < NOTE_COUNT; ++value)
   {
      const Note note = static_cast<Note>(value);
      for (int octave = 0; octave <= MAX_STAFF_POSITION / LETTER_COUNT; ++octave)
      {
         const NoteOctave candidate{.note = note, .octave = octave};
         if (pitchName(candidate) == name)
         {
            return candidate;
         }
      }
   }
   return std::nullopt;
}

int letterIndex(Note note)
{
   return static_cast<int>(note) / 3;
}

NoteModifier getModifier(Note note)
{
   return static_cast<NoteModifier>((static_cast<int>(note) % 3) - 1);
}

Note makeNote(int letter, NoteModifier modifier)
{
   bs_assert(letter >= 0 and letter < LETTER_COUNT, "Letter out of range");
   return static_cast<Note>((letter * 3) + static_cast<int>(modifier) + 1);
}

int toneIndex(Note note)
{
   const int tone =
      NATURAL_TONES.at(letterIndex(note)) + static_cast<int>(getModifier(note));
   return (tone + SEMITONES) % SEMITONES;
}

std::vector<Note> spellingsOfTone(int tone)
{
   std::vector<Note> out;
   for (int value = 0; value < NOTE_COUNT; ++value)
   {
      const Note note = static_cast<Note>(value);
      if (toneIndex(note) == tone)
      {
         out.push_back(note);
      }
   }
   return out;
}

Note chromaticNote(int tone)
{
   bs_assert(tone >= 0 and tone < SEMITONES, "Pitch class out of range");
   return CHROMATIC_NOTES.at(tone);
}

int noteOctaveIndex(NoteOctave note)
{
   return (SEMITONES * note.octave) + octaveOffset(note.note);
}

NoteOctave noteAtIndex(int index, Note spelling)
{
   const int offset = index - octaveOffset(spelling);
   bs_assert(offset % SEMITONES == 0, "Spelling does not match the pitch");
   return {.note = spelling, .octave = offset / SEMITONES};
}

std::vector<int> pitchSet(std::span<const NoteOctave> notes)
{
   std::vector<int> out;
   out.reserve(notes.size());
   for (const NoteOctave& note : notes)
   {
      out.push_back(noteOctaveIndex(note));
   }
   std::ranges::sort(out);
   const auto duplicates = std::ranges::unique(out);
   out.erase(duplicates.begin(), duplicates.end());
   return out;
}

int mapNoteToStaffIndex(NoteOctave note)
{
   return (LETTER_COUNT * note.octave) + NATURAL_STAFF_OFFSETS.at(letterIndex(note.note));
}

bool isPlayableOnStaff(NoteOctave note)
{
   const int staff_position = mapNoteToStaffIndex(note);
   return noteOctaveIndex(note) >= 0 and staff_position >= 0
      and staff_position <= MAX_STAFF_POSITION;
}

std::optional<Note> spellDegree(Note root, Degree degree)
{
   const int letter = (letterIndex(root) + degree.letter_offset) % LETTER_COUNT;
   const int tone = (toneIndex(root) + degree.semitones) % SEMITONES;
   for (const NoteModifier modifier :
        {NoteModifier::NATURAL, NoteModifier::SHARP, NoteModifier::FLAT})
   {
      const Note candidate = makeNote(letter, modifier);
      if (toneIndex(candidate) == tone)
      {
         return candidate;
      }
   }
   return std::nullopt;
}
