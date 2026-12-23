#pragma once

#include <array>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Enharmonic spellings are grouped by letter, three entries per letter:
// flat, natural, sharp. getModifier() relies on this ordering.
enum class Note
{
   Ab,
   A,
   As,
   Bb,
   B,
   Bs,
   Cb,
   C,
   Cs,
   Db,
   D,
   Ds,
   Eb,
   E,
   Es,
   Fb,
   F,
   Fs,
   Gb,
   G,
   Gs
};

inline std::string format_as(const Note& note)
{
   std::string_view str = [&]() {
      switch (note)
      {
      using enum Note;
      case Ab: return "Ab";
      case A: return "A";
      case As: return "A#";
      case Bb: return "Bb";
      case B: return "B";
      case Bs: return "B#";
      case Cb: return "Cb";
      case C: return "C";
      case Cs: return "C#";
      case Db: return "Db";
      case D: return "D";
      case Ds: return "D#";
      case Eb: return "Eb";
      case E: return "E";
      case Es: return "E#";
      case Fb: return "Fb";
      case F: return "F";
      case Fs: return "F#";
      case Gb: return "Gb";
      case G: return "G";
      case Gs: return "G#";
      }
      std::unreachable();
   }();
   return std::string{str};
}

enum class Key
{
   MAJOR,
   MINOR,
   MAJOR_PENTATONIC,
   MINOR_PENTATONIC
};

enum class NoteModifier
{
   FLAT = -1,
   NATURAL = 0,
   SHARP = 1,
};

struct NoteOctave
{
   Note note;
   int octave;

   bool operator==(const NoteOctave&) const = default;
};

// A single playable chord voicing: one note per string, in ascending string
// order (low E to high e). frets and strings are parallel to notes.
struct Chord
{
   std::vector<NoteOctave> notes;
   std::vector<int> frets;
   std::vector<int> strings; // 0 = low E ... 5 = high e

   bool operator==(const Chord&) const = default;
};

struct KeySignature
{
   NoteModifier accidental{NoteModifier::NATURAL};
   std::vector<NoteOctave> positions;
   std::array<NoteModifier, 7> letter_modifiers{};
};

struct SpelledNote
{
   NoteOctave note;
   std::optional<NoteModifier> accidental;
};

struct NoteSet
{
   std::vector<NoteOctave> notes;
   std::string name;
   std::vector<Chord> chords;
   std::string detail;
   bool freeplay{false};
   std::optional<KeySignature> key_signature;
};

// Fret positions are 1-based; the displayed name for position 8 is "IIX".
inline constexpr std::array<std::string_view, 9> FRET_POSITION_NAMES = {
   "I", "II", "III", "IV", "V", "VI", "VII", "IIX", "IX"};

// Highest staff position that can be drawn (with the existing ledger glyphs).
inline constexpr int MAX_STAFF_POSITION = 21;

std::optional<int> fretPositionFromName(std::string_view name);

Note mapIndexToNote(int index);
int toneIndex(Note note);
int noteOctaveIndex(NoteOctave note_octave);
int mapNoteToStaffIndex(NoteOctave note_octave);
NoteModifier getModifier(Note note);

bool notesAreEnharmonic(Note note1, Note note2);

int fretOfNote(NoteOctave note, int position);

// Guitar string helpers. String 0 is the low E string and string 5 is the high
// e string. The returned index uses the same absolute pitch scheme as
// noteOctaveIndex() (E0 = 0).
int openStringNoteIndex(int string);
NoteOctave noteAtStringFret(int string, int fret, Note spelling);

std::vector<Note> getAllNotes();
std::vector<Note> getNotesForKey(Note note, Key key);
KeySignature keySignatureForKey(Note note, Key key);
SpelledNote spellNoteInKey(NoteOctave detected, const KeySignature& key_signature);

std::vector<NoteOctave> noteOctavesForString(int string);
std::vector<NoteOctave> noteOctavesForPosition(int position);

std::vector<NoteOctave> notesInOctaves(std::span<const Note> notes, std::span<const int> octaves);
