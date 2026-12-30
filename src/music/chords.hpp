#pragma once

#include "music/fretboard.hpp"
#include "music/note.hpp"

#include <optional>
#include <span>
#include <string>
#include <string_view>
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

// A playable voicing: one note per string, from the lowest string up.
using Chord = std::vector<NoteOctave>;

// The voicings of one chord in one fret position on one set of strings.
struct ChordSet
{
   std::string name;
   std::string detail;
   std::vector<int> strings{}; // the string of each note, in every chord below
   std::vector<Chord> chords;
   // Set when every voicing is in one fret position (1-based).
   std::optional<int> position{};
};

// Where to play each note of one of the set's chords.
std::vector<FretPlace> fingeringOf(const Chord& chord, const ChordSet& set);

std::span<const ChordQuality> allChordQualities();

std::string_view chordQualityButtonLabel(ChordQuality quality);
std::string_view chordQualityName(ChordQuality quality);
int chordToneCount(ChordQuality quality);

// Spells the chord from its root up. The root may be respelled enharmonically
// so that every degree needs at most one sharp or flat.
std::vector<Note> spellChord(Note root, ChordQuality quality);

// Generates every playable voicing of the chord in the given positions, using
// only the given strings. Position/string combinations without one are omitted.
std::vector<ChordSet> generateChordSets(
   Note root,
   ChordQuality quality,
   std::span<const int> positions,
   std::span<const int> strings);
