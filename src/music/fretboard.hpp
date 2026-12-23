#pragma once

#include "music/note.hpp"

#include <array>
#include <optional>
#include <string_view>
#include <vector>

// Strings are numbered from 0 (low E) to 5 (high e) in standard tuning.
inline constexpr int STRING_COUNT = 6;
inline constexpr std::array<std::string_view, STRING_COUNT> STRING_NAMES = {
   "E", "A", "D", "G", "B", "e"};

// Fret positions are 1-based and cover four frets each. First position also
// includes the open strings.
inline constexpr std::array<std::string_view, 9> FRET_POSITION_NAMES = {
   "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX"};

// The highest fret used outside of fret positions.
inline constexpr int HIGHEST_FRET = 12;

struct FretPlace
{
   int string;
   int fret;

   bool operator==(const FretPlace&) const = default;
};

// Absolute pitch, as in noteOctaveIndex().
int pitchAtFret(int string, int fret);

std::vector<int> fretsInPosition(int position);
// The fret that plays the note in the position, if there is one.
std::optional<int> fretOfNote(NoteOctave note, int position);

// Everywhere the note can be played, up to HIGHEST_FRET.
std::vector<FretPlace> placesOfNote(NoteOctave note);

// Every spelling of every note on the string, up to the 12th fret.
std::vector<NoteOctave> noteOctavesForString(int string);
// Every spelling of the fretted notes, plus any open strings.
std::vector<NoteOctave> noteOctavesForPosition(int position);
