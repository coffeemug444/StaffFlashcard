#pragma once

#include "music/note.hpp"
#include "music/scales.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// How a note is written: its value, for showing it. Nothing is made of it
// when following a piece.
struct NoteValue
{
   enum class Beam : std::uint8_t
   {
      NONE,
      BEGIN,
      CONTINUE,
      END
   };
   // 0 is a whole note, 1 a half, 2 a quarter, 3 an eighth and so on.
   int halvings{0};
   int dots{0};
   std::optional<bool> stem_up; // if the file says
   Beam beam{Beam::NONE};
   int voice{1};
};

// A piece of music for one guitar, reduced to what has to be played in which
// order. Rhythm is not kept, only how the notes are written.
struct Piece
{
   std::string title; // empty if the file names none
   KeySignature key_signature;
   // Each step is everything that starts at the same time: one note, or
   // several notes of different pitches, lowest first.
   std::vector<std::vector<NoteOctave>> steps;
   // How each note of each step is written, in the order of the notes. Empty
   // if the file does not say; the notes are then shown as whole notes.
   std::vector<std::vector<NoteValue>> values;
   // The first step of every bar, in order, for showing bar lines. Empty if
   // the bars are not known.
   std::vector<std::size_t> bar_starts;
   // How many notes of the file were left out because they are too low or too
   // high for the guitar: usually misread ones in a scanned score.
   int left_out{0};
};
