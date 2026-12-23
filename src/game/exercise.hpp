#pragma once

#include "music/chords.hpp"
#include "music/note.hpp"
#include "music/piece.hpp"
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

// Shows whatever is played, spelled for the key.
struct Freeplay
{
   std::string name;
   KeySignature key_signature;
};

// A piece is played from its first step to its last.
using Exercise = std::variant<NotePractice, ChordPractice, Freeplay, Piece>;

// How to practise, whatever the exercise is. Freeplay ignores these, and a
// piece all but the fretboard hint: it always shows the next notes.
struct PracticeOptions
{
   // Ask for slowly answered notes and chords more often.
   bool smart{true};
   // Answer as many as possible in a minute, without help.
   bool sprint{false};
   // Show where to play after a few seconds.
   bool fretboard_hint{true};
   // Show the next few single notes as well, to read ahead.
   bool read_ahead{true};

   bool operator==(const PracticeOptions&) const = default;
};
