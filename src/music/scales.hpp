#pragma once

#include "music/note.hpp"

#include <array>
#include <optional>
#include <vector>

enum class Key
{
   MAJOR,
   MINOR,
   MAJOR_PENTATONIC,
   MINOR_PENTATONIC,
   DORIAN,
   PHRYGIAN,
   LYDIAN,
   MIXOLYDIAN,
   LOCRIAN,
   HARMONIC_MINOR,
   MELODIC_MINOR
};

struct KeySignature
{
   NoteModifier accidental{NoteModifier::NATURAL};
   std::vector<NoteOctave> positions;
   std::array<NoteModifier, LETTER_COUNT> letter_modifiers{};
};

struct SpelledNote
{
   NoteOctave note;
   // The accidental to draw, if the key signature does not already imply it.
   std::optional<NoteModifier> accidental;
};

// The root, or its enharmonic spelling if the scale would otherwise need a
// double sharp or flat: C# Lydian is written as Db Lydian.
Note rootForKey(Note root, Key key);

// Throws if a degree would need a double sharp or flat, which never happens
// for a root from rootForKey().
std::vector<Note> getNotesForKey(Note root, Key key);
// Every note of the scale that can be played and drawn.
std::vector<NoteOctave> noteOctavesForKey(Note root, Key key);

// Pentatonic scales use the signature of their parent major or minor scale,
// harmonic and melodic minor that of the natural minor, and the modes the one
// that contains exactly their notes.
KeySignature keySignatureForKey(Note root, Key key);
// Respells a heard pitch for the key.
SpelledNote spellNoteInKey(NoteOctave detected, const KeySignature& key_signature);
// Keeps the spelling, and draws an accidental only where it differs from the
// key signature.
SpelledNote spellInKey(NoteOctave note, const KeySignature& key_signature);
