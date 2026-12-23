#pragma once

#include "music/fretboard.hpp"
#include "music/note.hpp"

#include <span>
#include <vector>

// Chooses where on the fretboard to play each step of a piece: every step
// within reach of one hand position, with as little moving of the hand between
// steps as possible, and rather low on the neck than high.
//
// Returns one place per note of each step, in the order of its notes. A step
// that cannot be played at once gets no places.
std::vector<std::vector<FretPlace>> fingerSteps(
   std::span<const std::vector<NoteOctave>> steps);
