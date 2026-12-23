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
};

struct ChordPractice
{
   std::vector<ChordSet> sets;
};

// Shows whatever is played, spelled for the key.
struct Freeplay
{
   std::string name;
   KeySignature key_signature;
};

using Exercise = std::variant<NotePractice, ChordPractice, Freeplay>;

// How to practise, whatever the exercise is. Freeplay ignores these.
struct PracticeOptions
{
   // Ask for slowly answered notes and chords more often.
   bool smart{true};
   // Answer as many as possible in a minute, without help.
   bool sprint{false};
   // Show where to play after a few seconds.
   bool fretboard_hint{true};
   // Let answered notes fly off and new ones glide in.
   bool animate_notes{true};

   bool operator==(const PracticeOptions&) const = default;
};
