#pragma once

#include "music/note.hpp"

#include <array>
#include <optional>
#include <string_view>
#include <vector>

// Strings are numbered from 0 (low E) to 5 (high e) in standard tuning.
inline constexpr int STRING_COUNT = 6;

// Fret positions are 1-based and cover four frets each. First position also
// includes the open strings.
inline constexpr std::array<std::string_view, 9> FRET_POSITION_NAMES = {
   "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX"};

// Absolute pitch, as in noteOctaveIndex().
int pitchAtFret(int string, int fret);

std::vector<int> fretsInPosition(int position);
// The fret that plays the note in the position, if there is one.
std::optional<int> fretOfNote(NoteOctave note, int position);

// Every spelling of every note on the string, up to the 12th fret.
std::vector<NoteOctave> noteOctavesForString(int string);
// Every spelling of the fretted notes, plus any open strings.
std::vector<NoteOctave> noteOctavesForPosition(int position);
