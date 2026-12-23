#pragma once

#include <array>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// Enharmonic spellings are grouped by letter, three entries per letter:
// flat, natural, sharp. The helpers below rely on this ordering.
enum class Note
{
   Ab, A, As,
   Bb, B, Bs,
   Cb, C, Cs,
   Db, D, Ds,
   Eb, E, Es,
   Fb, F, Fs,
   Gb, G, Gs
};

inline constexpr int NOTE_COUNT = 21;
inline constexpr int LETTER_COUNT = 7;
inline constexpr int SEMITONES = 12;

enum class NoteModifier
{
   FLAT = -1,
   NATURAL = 0,
   SHARP = 1,
};

// Octaves run from E to D#, so the open low E string is {E, 0}.
struct NoteOctave
{
   Note note;
   int octave;

   bool operator==(const NoteOctave&) const = default;
};

// An interval above a root: how many letters up, and how many semitones up.
struct Degree
{
   int letter_offset;
   int semitones;
};

// One spelling per pitch class, chosen so that major, minor, and both
// pentatonic scales never need a double sharp or flat.
inline constexpr std::array<Note, SEMITONES> ROOT_NOTES = {
   Note::C, Note::Cs, Note::D, Note::Eb, Note::E, Note::F,
   Note::Fs, Note::G, Note::Ab, Note::A, Note::Bb, Note::B};

// Highest staff position that can be drawn with the available ledger glyphs.
inline constexpr int MAX_STAFF_POSITION = 21;

std::string_view noteName(Note note);
// The name with the octave as musicians count it, from C to B: the open low E
// string is E2.
std::string pitchName(NoteOctave note);

// The inverse of pitchName(); empty if the text is not one.
std::optional<NoteOctave> parsePitchName(std::string_view name);

// Letters are indexed A..G as 0..6.
int letterIndex(Note note);
NoteModifier getModifier(Note note);
Note makeNote(int letter, NoteModifier modifier);

// Pitch class: 0..11 with A = 0.
int toneIndex(Note note);
// Every spelling that sounds as the given pitch class.
std::vector<Note> spellingsOfTone(int tone);
// The natural or sharp spelling of a pitch class.
Note chromaticNote(int tone);

// Absolute pitch in semitones above the open low E string.
int noteOctaveIndex(NoteOctave note);
// Inverse of noteOctaveIndex() for a spelling with the matching pitch class.
NoteOctave noteAtIndex(int index, Note spelling);
// The sorted, distinct absolute pitches of some notes.
std::vector<int> pitchSet(std::span<const NoteOctave> notes);

// Diatonic staff position, with the open low E string at 0.
int mapNoteToStaffIndex(NoteOctave note);
// Whether the note can be drawn and is not below the open low E string.
bool isPlayableOnStaff(NoteOctave note);

// Spells the note a degree above the root, or returns nullopt if that would
// need a double sharp or flat.
std::optional<Note> spellDegree(Note root, Degree degree);
