#pragma once

#include "music/types.hpp"

#include <span>
#include <string>
#include <vector>

enum class ChordQuality
{
   MAJOR,
   MINOR,
   DIMINISHED,
   AUGMENTED,
   DOMINANT_SEVENTH,
   MAJOR_SEVENTH,
   MINOR_SEVENTH,
   HALF_DIMINISHED_SEVENTH,
   DIMINISHED_SEVENTH,
};

std::span<const ChordQuality> allChordQualities();

const char* chordQualityButtonLabel(ChordQuality quality);
const char* chordQualityName(ChordQuality quality);
int chordToneCount(ChordQuality quality);

// Chooses an enharmonic spelling of the root that lets every chord degree be
// spelled with at most one sharp or flat.
Note spellChordRoot(Note root, ChordQuality quality);
std::vector<Note> spellChord(Note root, ChordQuality quality);

// Generates every playable voicing of the selected chord in the selected
// positions (1..9), using only strings in the selected string list (0..5).
// Each returned NoteSet corresponds to one position/string-combination pair
// that contains at least one voicing.
std::vector<NoteSet> generateChordSets(
   Note root,
   ChordQuality quality,
   std::span<const int> positions,
   std::span<const int> strings);
