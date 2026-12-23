#include "scales.hpp"

#include "bs_assert.hpp"

#include <algorithm>
#include <span>
#include <utility>

namespace
{

constexpr std::array<Degree, 7> MAJOR_SCALE = {{
   {0, 0}, {1, 2}, {2, 4}, {3, 5}, {4, 7}, {5, 9}, {6, 11},
}};
constexpr std::array<Degree, 7> MINOR_SCALE = {{
   {0, 0}, {1, 2}, {2, 3}, {3, 5}, {4, 7}, {5, 8}, {6, 10},
}};
constexpr std::array<Degree, 5> MAJOR_PENTATONIC_SCALE = {{
   {0, 0}, {1, 2}, {2, 4}, {4, 7}, {5, 9},
}};
constexpr std::array<Degree, 5> MINOR_PENTATONIC_SCALE = {{
   {0, 0}, {2, 3}, {3, 5}, {4, 7}, {6, 10},
}};

// Standard treble-clef key signature positions, in the order they are added.
constexpr std::array<NoteOctave, 7> SHARP_POSITIONS = {{
   {Note::Fs, 2}, // top line
   {Note::Cs, 1}, // third space
   {Note::Gs, 2}, // space above top line
   {Note::Ds, 1}, // fourth line
   {Note::As, 1}, // second space
   {Note::Es, 2}, // top space
   {Note::Bs, 1}, // middle line
}};
constexpr std::array<NoteOctave, 7> FLAT_POSITIONS = {{
   {Note::Bb, 1}, // middle line
   {Note::Eb, 2}, // top space
   {Note::Ab, 1}, // second space
   {Note::Db, 1}, // fourth line
   {Note::Gb, 1}, // second line
   {Note::Cb, 1}, // third space
   {Note::Fb, 1}, // bottom space
}};

std::span<const Degree> scaleDegrees(Key key)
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

Key parentKey(Key key)
{
   switch (key)
   {
   case Key::MAJOR:
   case Key::MAJOR_PENTATONIC: return Key::MAJOR;
   case Key::MINOR:
   case Key::MINOR_PENTATONIC: return Key::MINOR;
   }
   std::unreachable();
}

} // namespace

std::vector<Note> getNotesForKey(Note root, Key key)
{
   std::vector<Note> notes;
   for (const Degree& degree : scaleDegrees(key))
   {
      const std::optional<Note> note = spellDegree(root, degree);
      bs_assert(note.has_value(), "Scale requires double sharps or flats");
      notes.push_back(*note);
   }
   return notes;
}

std::vector<NoteOctave> noteOctavesForKey(Note root, Key key)
{
   const std::vector<Note> scale = getNotesForKey(root, key);
   std::vector<NoteOctave> out;
   for (int octave = 0; octave <= MAX_STAFF_POSITION / LETTER_COUNT; ++octave)
   {
      for (const Note note : scale)
      {
         const NoteOctave candidate{.note = note, .octave = octave};
         if (isPlayableOnStaff(candidate))
         {
            out.push_back(candidate);
         }
      }
   }
   return out;
}

KeySignature keySignatureForKey(Note root, Key key)
{
   KeySignature result{};
   std::ptrdiff_t accidental_count = 0;
   for (const Note note : getNotesForKey(root, parentKey(key)))
   {
      const NoteModifier modifier = getModifier(note);
      result.letter_modifiers.at(letterIndex(note)) = modifier;
      if (modifier != NoteModifier::NATURAL)
      {
         bs_assert(
            accidental_count == 0 or modifier == result.accidental,
            "Key signature mixes sharps and flats");
         result.accidental = modifier;
         ++accidental_count;
      }
   }

   const auto& positions =
      result.accidental == NoteModifier::FLAT ? FLAT_POSITIONS : SHARP_POSITIONS;
   result.positions.assign(
      positions.begin(), std::next(positions.begin(), accidental_count));
   return result;
}

SpelledNote spellNoteInKey(NoteOctave detected, const KeySignature& key_signature)
{
   const int index = noteOctaveIndex(detected);
   const std::vector<Note> spellings = spellingsOfTone(toneIndex(detected.note));

   // 1. The pitch belongs to the key signature, so no accidental is drawn.
   for (const Note spelling : spellings)
   {
      if (getModifier(spelling) == key_signature.letter_modifiers.at(letterIndex(spelling)))
      {
         return {.note = noteAtIndex(index, spelling), .accidental = std::nullopt};
      }
   }

   // 2. A natural cancels a key-signature accidental. 3. Otherwise the note is
   // chromatic: prefer flats in flat keys and sharps everywhere else.
   const NoteModifier chromatic = key_signature.accidental == NoteModifier::FLAT
                                     ? NoteModifier::FLAT
                                     : NoteModifier::SHARP;
   for (const NoteModifier modifier : {NoteModifier::NATURAL, chromatic})
   {
      const auto spelling = std::ranges::find(spellings, modifier, getModifier);
      if (spelling != spellings.end())
      {
         return {.note = noteAtIndex(index, *spelling), .accidental = modifier};
      }
   }
   // Every pitch class has a natural, or both a sharp and a flat, spelling.
   std::unreachable();
}
