#pragma once

#include "music/note.hpp"
#include "music/scales.hpp"

#include <string>
#include <vector>

// A piece of music for one guitar, reduced to what has to be played in which
// order. Rhythm is not kept.
struct Piece
{
   std::string title; // empty if the file names none
   KeySignature key_signature;
   // Each step is everything that starts at the same time: one note, or
   // several notes of different pitches, lowest first.
   std::vector<std::vector<NoteOctave>> steps;
};
