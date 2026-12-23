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
   MINOR_PENTATONIC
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

// Throws if a degree would need a double sharp or flat, which never happens
// for the roots in ROOT_NOTES.
std::vector<Note> getNotesForKey(Note root, Key key);
// Every note of the scale that can be played and drawn.
std::vector<NoteOctave> noteOctavesForKey(Note root, Key key);

// Pentatonic scales use the signature of their parent major or minor scale.
KeySignature keySignatureForKey(Note root, Key key);
SpelledNote spellNoteInKey(NoteOctave detected, const KeySignature& key_signature);
