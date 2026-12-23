#include "types.hpp"

#include "bs_assert.hpp"

#include <algorithm>
#include <ranges>
#include <stdexcept>

namespace
{

// Letters are indexed A, B, C, D, E, F, G to match the Note enum ordering.
constexpr std::array<int, 7> NATURAL_TONES = {0, 2, 3, 5, 7, 8, 10};
// Staff placement is letter-based; each octave spans seven letter steps (E at 0).
constexpr std::array<int, 7> NATURAL_STAFF_OFFSETS = {3, 4, 5, 6, 0, 1, 2};
// Chromatic note index (noteOctaveIndex) of each open guitar string E A D G B e.
constexpr std::array<int, 6> OPEN_STRING_INDEXES = {0, 5, 10, 15, 19, 24};
constexpr std::array<Note, 12> CHROMATIC_NOTES = {
   Note::A, Note::As, Note::B, Note::C, Note::Cs, Note::D,
   Note::Ds, Note::E, Note::F, Note::Fs, Note::G, Note::Gs};
constexpr std::array<Note, 21> ALL_NOTES = {
   Note::Ab, Note::A, Note::As, Note::Bb, Note::B, Note::Bs,
   Note::Cb, Note::C, Note::Cs, Note::Db, Note::D, Note::Ds,
   Note::Eb, Note::E, Note::Es, Note::Fb, Note::F, Note::Fs,
   Note::Gb, Note::G, Note::Gs};

int letterIndex(Note note)
{
   return static_cast<int>(note) / 3;
}

struct ScaleDegree
{
   int letter_offset;
   int semitone;
};

constexpr std::array<ScaleDegree, 7> MAJOR_SCALE = {{
   {0, 0}, {1, 2}, {2, 4}, {3, 5}, {4, 7}, {5, 9}, {6, 11},
}};
constexpr std::array<ScaleDegree, 7> MINOR_SCALE = {{
   {0, 0}, {1, 2}, {2, 3}, {3, 5}, {4, 7}, {5, 8}, {6, 10},
}};
constexpr std::array<ScaleDegree, 5> MAJOR_PENTATONIC_SCALE = {{
   {0, 0}, {1, 2}, {2, 4}, {4, 7}, {5, 9},
}};
constexpr std::array<ScaleDegree, 5> MINOR_PENTATONIC_SCALE = {{
   {0, 0}, {2, 3}, {3, 5}, {4, 7}, {6, 10},
}};

std::span<const ScaleDegree> scaleDegrees(Key key)
{
   switch (key)
   {
   case Key::MAJOR: return MAJOR_SCALE;
   case Key::MINOR: return MINOR_SCALE;
   case Key::MAJOR_PENTATONIC: return MAJOR_PENTATONIC_SCALE;
   case Key::MINOR_PENTATONIC: return MINOR_PENTATONIC_SCALE;
   }
   std::unreachable();
}

struct Spelling
{
   Note first;
   std::optional<Note> second;
   int second_octave_offset = 0;
};

constexpr std::array<Spelling, 12> SPELLINGS = {{
   {Note::E, Note::Fb},
   {Note::Es, Note::F},
   {Note::Fs, Note::Gb},
   {Note::G, std::nullopt},
   {Note::Gs, Note::Ab},
   {Note::A, std::nullopt},
   {Note::As, Note::Bb},
   {Note::B, Note::Cb},
   {Note::Bs, Note::C},
   {Note::Cs, Note::Db},
   {Note::D, std::nullopt},
   {Note::Ds, Note::Eb, 1},
}};

std::vector<NoteOctave> noteOctavesForFretPosition(int string, int fret)
{
   bs_assert(string >= 0 && string < std::ssize(OPEN_STRING_INDEXES));
   if (string < 0 or string >= std::ssize(OPEN_STRING_INDEXES))
   {
      std::unreachable();
   }

   const int absolute_note = fret + OPEN_STRING_INDEXES.at(string);
   const int octave = absolute_note / 12;
   const int pitch = absolute_note % 12;
   const Spelling& spelling = SPELLINGS.at(pitch);

   std::vector<NoteOctave> notes;
   notes.push_back({spelling.first, octave});
   if (spelling.second.has_value())
   {
      notes.push_back({*spelling.second, octave + spelling.second_octave_offset});
   }
   return notes;
}

} // namespace

std::optional<int> fretPositionFromName(std::string_view name)
{
   for (std::size_t i = 0; i < FRET_POSITION_NAMES.size(); ++i)
   {
      if (FRET_POSITION_NAMES.at(i) == name)
      {
         return static_cast<int>(i) + 1;
      }
   }
   return std::nullopt;
}

int mapNoteToStaffIndex(NoteOctave note_octave)
{
   const int offset = 7 * note_octave.octave;
   const int letter = letterIndex(note_octave.note);
   return NATURAL_STAFF_OFFSETS.at(letter) + offset;
}

Note mapIndexToNote(int index)
{
   if (index < 0 or index >= static_cast<int>(CHROMATIC_NOTES.size()))
   {
      std::unreachable();
   }
   return CHROMATIC_NOTES.at(index);
}

int toneIndex(Note note)
{
   const int letter = letterIndex(note);
   const int modifier = static_cast<int>(getModifier(note));
   return (NATURAL_TONES.at(letter) + modifier + 12) % 12;
}

int noteOctaveIndex(NoteOctave note_octave)
{
   const int letter = letterIndex(note_octave.note);
   const int natural_offset = (NATURAL_TONES.at(letter) + 5) % 12;
   const int modifier = static_cast<int>(getModifier(note_octave.note));
   return (12 * note_octave.octave) + natural_offset + modifier;
}

NoteModifier getModifier(Note note)
{
   switch (static_cast<int>(note) % 3)
   {
   case 0: return NoteModifier::FLAT;
   case 1: return NoteModifier::NATURAL;
   case 2: return NoteModifier::SHARP;
   default: std::unreachable();
   }
}

bool notesAreEnharmonic(Note note1, Note note2)
{
   return toneIndex(note1) == toneIndex(note2);
}

int fretOfNote(NoteOctave note, int position)
{
   const int note_index = noteOctaveIndex(note);

   if (position == 1)
   {
      if (std::ranges::contains(OPEN_STRING_INDEXES, note_index))
      {
         return 0;
      }
   }

   for (int fret = position; fret < position + 4; ++fret)
   {
      const bool playable = std::ranges::any_of(OPEN_STRING_INDEXES, [&](int open_index) {
         return open_index + fret == note_index;
      });
      if (playable)
      {
         return fret;
      }
   }
   return -1;
}

std::vector<NoteOctave> notesInOctaves(std::span<const Note> notes, std::span<const int> octaves)
{
   std::vector<NoteOctave> out;
   for (int octave : octaves)
   {
      for (Note note : notes)
      {
         out.push_back(NoteOctave{.note=note, .octave=octave});
      }
   }
   return out;
}

int openStringNoteIndex(int string)
{
   bs_assert(string >= 0 && string < std::ssize(OPEN_STRING_INDEXES));
   if (string < 0 or string >= std::ssize(OPEN_STRING_INDEXES))
   {
      std::unreachable();
   }
   return OPEN_STRING_INDEXES.at(static_cast<std::size_t>(string));
}

NoteOctave noteAtStringFret(int string, int fret, Note spelling)
{
   bs_assert(fret >= 0);
   const int absolute_note = openStringNoteIndex(string) + fret;
   const int letter = letterIndex(spelling);
   const int natural_offset = (NATURAL_TONES.at(static_cast<std::size_t>(letter)) + 5) % 12;
   const int modifier = static_cast<int>(getModifier(spelling));
   const int octave = (absolute_note - natural_offset - modifier) / 12;
   const NoteOctave result{spelling, octave};
   bs_assert(noteOctaveIndex(result) == absolute_note);
   return result;
}

std::vector<NoteOctave> noteOctavesForString(int string)
{
   std::vector<NoteOctave> out;
   for (int fret = 0; fret <= 12; ++fret)
   {
      const auto notes = noteOctavesForFretPosition(string, fret);
      out.insert(out.end(), notes.begin(), notes.end());
   }
   return out;
}

std::vector<NoteOctave> noteOctavesForPosition(int position)
{
   std::vector<NoteOctave> out;
   for (int string = 0; string < std::ssize(OPEN_STRING_INDEXES); ++string)
   {
      for (int fret = position; fret < position + 4; ++fret)
      {
         const auto notes = noteOctavesForFretPosition(string, fret);
         out.insert(out.end(), notes.begin(), notes.end());
      }
   }

   if (position == 1)
   {
      // Open strings are part of first position.
      out.emplace_back(Note::E, 0);
      out.emplace_back(Note::A, 0);
      out.emplace_back(Note::D, 0);
      out.emplace_back(Note::G, 1);
      out.emplace_back(Note::B, 1);
      out.emplace_back(Note::E, 2);
   }

   return out;
}

std::vector<Note> getAllNotes()
{
   return {ALL_NOTES.begin(), ALL_NOTES.end()};
}

std::vector<Note> getNotesForKey(Note note, Key key)
{
   const int root_letter = letterIndex(note);
   const int root_tone = toneIndex(note);

   std::vector<Note> notes;
   for (const ScaleDegree& degree : scaleDegrees(key))
   {
      const int letter = (root_letter + degree.letter_offset) % 7;
      const int target_tone = (root_tone + degree.semitone) % 12;
      const int accidental = (target_tone - NATURAL_TONES.at(letter) + 12) % 12;

      NoteModifier modifier{};
      if (accidental == 0)
      {
         modifier = NoteModifier::NATURAL;
      }
      else if (accidental == 1)
      {
         modifier = NoteModifier::SHARP;
      }
      else if (accidental == 11)
      {
         modifier = NoteModifier::FLAT;
      }
      else
      {
         throw std::runtime_error("Scale requires double sharps or flats");
      }

      const int modifier_index = static_cast<int>(modifier) + 1;
      notes.push_back(static_cast<Note>((letter * 3) + modifier_index));
   }
   return notes;
}

KeySignature keySignatureForKey(Note note, Key key)
{
   Key diatonic_key = key;
   if (key == Key::MAJOR_PENTATONIC)
   {
      diatonic_key = Key::MAJOR;
   }
   else if (key == Key::MINOR_PENTATONIC)
   {
      diatonic_key = Key::MINOR;
   }

   const std::vector<Note> scale_notes = getNotesForKey(note, diatonic_key);
   KeySignature result{};
   result.letter_modifiers.fill(NoteModifier::NATURAL);

   int sharp_count = 0;
   int flat_count = 0;
   for (const Note scale_note : scale_notes)
   {
      const NoteModifier modifier = getModifier(scale_note);
      result.letter_modifiers.at(static_cast<std::size_t>(letterIndex(scale_note))) =
         modifier;
      if (modifier == NoteModifier::SHARP)
      {
         ++sharp_count;
      }
      else if (modifier == NoteModifier::FLAT)
      {
         ++flat_count;
      }
   }

   // Standard treble-clef key signature positions, ordered F C G D A E B
   // for sharps and B E A D G C F for flats. Every position stays between
   // F just above the bottom line and G just over the top line.
   static constexpr std::array<NoteOctave, 7> SHARP_POSITIONS = {{
      {Note::Fs, 2}, // top line
      {Note::Cs, 1}, // third space
      {Note::Gs, 2}, // space above top line
      {Note::Ds, 1}, // fourth line
      {Note::As, 1}, // second space
      {Note::Es, 2}, // top space
      {Note::Bs, 1}, // middle line
   }};
   static constexpr std::array<NoteOctave, 7> FLAT_POSITIONS = {{
      {Note::Bb, 1}, // middle line
      {Note::Eb, 2}, // top space
      {Note::Ab, 1}, // second space
      {Note::Db, 1}, // fourth line
      {Note::Gb, 1}, // second line
      {Note::Cb, 1}, // third space
      {Note::Fb, 1}, // bottom space
   }};

   if (sharp_count > 0)
   {
      bs_assert(flat_count == 0);
      result.accidental = NoteModifier::SHARP;
      result.positions.assign(
         SHARP_POSITIONS.begin(),
         std::next(SHARP_POSITIONS.begin(), sharp_count));
   }
   else if (flat_count > 0)
   {
      result.accidental = NoteModifier::FLAT;
      result.positions.assign(
         FLAT_POSITIONS.begin(),
         std::next(FLAT_POSITIONS.begin(), flat_count));
   }
   return result;
}

SpelledNote spellNoteInKey(NoteOctave detected, const KeySignature& key_signature)
{
   const int target_index = noteOctaveIndex(detected);

   auto findMatchingOctave = [&](Note candidate) -> std::optional<NoteOctave> {
      for (int delta = -1; delta <= 1; ++delta)
      {
         const NoteOctave note_octave{candidate, detected.octave + delta};
         if (noteOctaveIndex(note_octave) == target_index)
         {
            return note_octave;
         }
      }
      return std::nullopt;
   };

   // 1. Check if the pitch belongs to the key signature (no accidental marker).
   for (int letter = 0; letter < 7; ++letter)
   {
      const NoteModifier modifier =
         key_signature.letter_modifiers.at(static_cast<std::size_t>(letter));
      const int modifier_index = static_cast<int>(modifier) + 1;
      const Note candidate = static_cast<Note>((letter * 3) + modifier_index);
      if (const std::optional<NoteOctave> match = findMatchingOctave(candidate))
      {
         return {.note=*match, .accidental=std::nullopt};
      }
   }

   // 2. Check if it is a natural note cancelling a key-signature accidental.
   for (int letter = 0; letter < 7; ++letter)
   {
      const Note candidate = static_cast<Note>((letter * 3) + 1);
      if (const std::optional<NoteOctave> match = findMatchingOctave(candidate))
      {
         return {.note=*match, .accidental=NoteModifier::NATURAL};
      }
   }

   // 3. Chromatic note outside the key: prefer flats in flat keys, sharps otherwise.
   const NoteModifier preferred_modifier =
      key_signature.accidental == NoteModifier::FLAT
         ? NoteModifier::FLAT
         : NoteModifier::SHARP;
   const int modifier_index = static_cast<int>(preferred_modifier) + 1;
   for (int letter = 0; letter < 7; ++letter)
   {
      const Note candidate = static_cast<Note>((letter * 3) + modifier_index);
      if (const std::optional<NoteOctave> match = findMatchingOctave(candidate))
      {
         return {.note=*match, .accidental=preferred_modifier};
      }
   }

   return {.note=detected, .accidental=getModifier(detected.note)};
}
