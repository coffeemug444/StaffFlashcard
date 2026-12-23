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
   std::string_view button_label; // "Minor 3rd"
   std::string_view short_label;  // "m3"
   std::string_view name;         // "minor 3rd"
   Degree degree;
};

// From the minor 2nd to the octave. Saved selections store indices into this,
// so only append to it.
inline constexpr std::array<Interval, 12> INTERVALS = {{
   {"Minor 2nd", "m2", "minor 2nd", {1, 1}},
   {"Major 2nd", "M2", "major 2nd", {1, 2}},
   {"Minor 3rd", "m3", "minor 3rd", {2, 3}},
   {"Major 3rd", "M3", "major 3rd", {2, 4}},
   {"Perfect 4th", "P4", "perfect 4th", {3, 5}},
   {"Tritone", "TT", "tritone", {3, 6}},
   {"Perfect 5th", "P5", "perfect 5th", {4, 7}},
   {"Minor 6th", "m6", "minor 6th", {5, 8}},
   {"Major 6th", "M6", "major 6th", {5, 9}},
   {"Minor 7th", "m7", "minor 7th", {6, 10}},
   {"Major 7th", "M7", "major 7th", {6, 11}},
   {"Octave", "P8", "octave", {7, 12}},
}};

// Generates every way to play the interval above the root in the given
// positions, on two strings that are at most one string apart. The root is the
// lower note, and may be respelled so that the upper one needs at most one
// sharp or flat. The sets work like chords of two notes. Minor 2nds on the low
// E string are left out, because they cannot be recognised reliably.
std::vector<ChordSet> generateIntervalSets(
   Note root,
   const Interval& interval,
   std::span<const int> positions);
