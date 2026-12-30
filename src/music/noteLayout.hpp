#pragma once

#include "music/note.hpp"
#include "music/scales.hpp"

#include <span>
#include <vector>

// How notes that are played together are written beside each other on a staff.

// Whether each note head is moved to the right of the others: every other note
// of adjacent staff positions (seconds), so that the heads do not overlap.
std::vector<bool> headsMovedAside(std::span<const NoteOctave> notes);

// Gives each accidental a column, counted leftwards from the one next to the
// notes, so that accidentals of notes that are close together do not overlap.
// As in printed music, the highest note gets the nearest column.
std::vector<int> accidentalColumns(std::span<const SpelledNote> notes);
