#pragma once

#include "music/chords.hpp"
#include "music/note.hpp"
#include "music/scales.hpp"

#include <optional>
#include <string>
#include <variant>
#include <vector>

struct NoteSet
{
   std::string name;
   std::vector<NoteOctave> notes;
   // Set when the notes come from one fret position (1-based).
   std::optional<int> position{};
   // Set when the notes come from one string.
   std::optional<int> string{};
};

struct NotePractice
{
   std::vector<NoteSet> sets;
   // Set when every note belongs to one key: the notes are then written with
   // its key signature.
   std::optional<KeySignature> key_signature{};
};

struct ChordPractice
{
   std::vector<ChordSet> sets;
   // What one target is called: a chord, or an interval of two notes.
   std::string unit{"chord"};
};

using Exercise = std::variant<NotePractice, ChordPractice>;
