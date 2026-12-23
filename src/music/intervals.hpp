#pragma once

#include "music/chords.hpp"
#include "music/note.hpp"

#include <array>
#include <span>
#include <string_view>
#include <vector>

// Two notes played together, named by the distance from the lower one.
struct Interval
{
   std::string_view short_label;  // "m3"
   std::string_view name;         // "minor 3rd"
   Degree degree;
};

// From the minor 2nd to the minor 6th: what two neighbouring strings reach
// within a position. Saved selections store indices into this, so only append
// to it. (It once went on to the octave; those indices are ignored when read.)
inline constexpr std::array<Interval, 8> INTERVALS = {{
   {"m2", "minor 2nd", {1, 1}},
   {"M2", "major 2nd", {1, 2}},
   {"m3", "minor 3rd", {2, 3}},
   {"M3", "major 3rd", {2, 4}},
   {"P4", "perfect 4th", {3, 5}},
   {"TT", "tritone", {3, 6}},
   {"P5", "perfect 5th", {4, 7}},
   {"m6", "minor 6th", {5, 8}},
}};

// The strings the lower note can be on: all but the high e.
inline constexpr int ROOT_STRING_COUNT = STRING_COUNT - 1;

// Generates every way to play the interval with the root on one of the given
// strings and the other note above it on the next string, up to HIGHEST_FRET
// and within the reach of a hand: one set for each string that has one. The
// root is the lower note, spelled as given unless the upper one would then need
// a double sharp or flat. The sets work like chords of two notes. Minor 2nds on
// the low E string are left out, because they cannot be recognised reliably.
std::vector<ChordSet> generateIntervalSets(
   Note root,
   const Interval& interval,
   std::span<const int> root_strings);
