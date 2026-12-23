#pragma once

#include "music/chords.hpp"
#include "music/fretboard.hpp"
#include "music/note.hpp"
#include "music/scales.hpp"

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

struct NoteSet
{
   std::vector<NoteOctave> notes;
   std::string name;
   std::vector<Chord> chords;
   std::string detail;
   bool freeplay{false};
   std::optional<KeySignature> key_signature;
};

inline std::optional<int> fretPositionFromName(std::string_view name)
{
   const auto it = std::ranges::find(FRET_POSITION_NAMES, name);
   if (it == FRET_POSITION_NAMES.end())
   {
      return std::nullopt;
   }
   return static_cast<int>(it - FRET_POSITION_NAMES.begin()) + 1;
}
