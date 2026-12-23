#include "music/chords.hpp"
#include "music/fretboard.hpp"
#include "music/note.hpp"
#include "music/scales.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <numeric>
#include <set>
#include <string>
#include <vector>

namespace
{

constexpr std::array KEYS = {
   Key::MAJOR, Key::MINOR, Key::MAJOR_PENTATONIC, Key::MINOR_PENTATONIC};
constexpr std::array<int, 6> ALL_STRINGS = {0, 1, 2, 3, 4, 5};
constexpr std::array<int, 9> ALL_POSITIONS = {1, 2, 3, 4, 5, 6, 7, 8, 9};

std::string spelled(const std::vector<Note>& notes)
{
   std::string out;
   for (const Note note : notes)
   {
      out += (out.empty() ? "" : " ") + std::string{noteName(note)};
   }
   return out;
}

} // namespace

TEST_CASE("pitch and staff indices agree with the instrument")
{
   CHECK(noteOctaveIndex({Note::E, 0}) == 0);
   CHECK(noteOctaveIndex({Note::Eb, 1}) == 11);
   CHECK(noteOctaveIndex({Note::Ds, 0}) == 11);
   CHECK(noteOctaveIndex({Note::E, 3}) == 36);
   CHECK(mapNoteToStaffIndex({Note::E, 0}) == 0);
   CHECK(mapNoteToStaffIndex({Note::E, 3}) == MAX_STAFF_POSITION);

   for (int value = 0; value < 21; ++value)
   {
      const Note note = static_cast<Note>(value);
      CHECK((noteOctaveIndex({note, 1}) + 7) % 12 == toneIndex(note));
   }
}

TEST_CASE("scales are spelled with one letter per degree")
{
   CHECK(spelled(getNotesForKey(Note::C, Key::MAJOR)) == "C D E F G A B");
   CHECK(spelled(getNotesForKey(Note::Fs, Key::MAJOR)) == "F# G# A# B C# D# E#");
   CHECK(spelled(getNotesForKey(Note::Ab, Key::MINOR)) == "Ab Bb Cb Db Eb Fb Gb");
   CHECK(spelled(getNotesForKey(Note::A, Key::MINOR_PENTATONIC)) == "A C D E G");
   for (const Note root : ROOT_NOTES)
   {
      for (const Key key : KEYS)
      {
         CHECK_NOTHROW(getNotesForKey(root, key));
      }
   }
   CHECK_THROWS(getNotesForKey(Note::Gs, Key::MAJOR));
}

TEST_CASE("scale practice only asks for playable notes")
{
   for (const Note root : ROOT_NOTES)
   {
      for (const Key key : KEYS)
      {
         for (const NoteOctave& note : noteOctavesForKey(root, key))
         {
            CHECK(noteOctaveIndex(note) >= 0);
            CHECK(mapNoteToStaffIndex(note) <= MAX_STAFF_POSITION);
         }
      }
   }
   const std::vector<NoteOctave> eb_major = noteOctavesForKey(Note::Eb, Key::MAJOR);
   CHECK_FALSE(std::ranges::contains(eb_major, NoteOctave{Note::Eb, 0}));
   CHECK(std::ranges::contains(eb_major, NoteOctave{Note::Eb, 3}));
}

TEST_CASE("key signatures")
{
   CHECK(keySignatureForKey(Note::C, Key::MAJOR).positions.empty());

   const KeySignature d_major = keySignatureForKey(Note::D, Key::MAJOR);
   CHECK(d_major.accidental == NoteModifier::SHARP);
   CHECK(d_major.positions == std::vector<NoteOctave>{{Note::Fs, 2}, {Note::Cs, 1}});
   CHECK(keySignatureForKey(Note::D, Key::MAJOR_PENTATONIC).positions == d_major.positions);
   CHECK(keySignatureForKey(Note::Ab, Key::MINOR).positions.size() == 7);
}

TEST_CASE("notes are respelled for the key")
{
   const KeySignature f_major = keySignatureForKey(Note::F, Key::MAJOR);
   const SpelledNote in_key = spellNoteInKey({Note::As, 1}, f_major);
   CHECK(in_key.note == NoteOctave{Note::Bb, 1});
   CHECK_FALSE(in_key.accidental.has_value());

   const SpelledNote cancelled = spellNoteInKey({Note::B, 1}, f_major);
   CHECK(cancelled.note == NoteOctave{Note::B, 1});
   CHECK(cancelled.accidental == NoteModifier::NATURAL);

   // D#/Eb straddles the octave boundary.
   const SpelledNote chromatic = spellNoteInKey({Note::Ds, 0}, f_major);
   CHECK(chromatic.note == NoteOctave{Note::Eb, 1});
   CHECK(chromatic.accidental == NoteModifier::FLAT);

   for (const Note root : ROOT_NOTES)
   {
      const KeySignature signature = keySignatureForKey(root, Key::MAJOR);
      for (int index = 0; index < 37; ++index)
      {
         const NoteOctave detected = noteAtIndex(index, chromaticNote((index + 7) % 12));
         CHECK(noteOctaveIndex(spellNoteInKey(detected, signature).note) == index);
      }
   }
}

TEST_CASE("string and position notes are playable where they claim to be")
{
   for (const int string : ALL_STRINGS)
   {
      const int open = pitchAtFret(string, 0);
      std::set<int> pitches;
      for (const NoteOctave& note : noteOctavesForString(string))
      {
         pitches.insert(noteOctaveIndex(note));
      }
      CHECK(pitches.size() == 13);
      CHECK(*pitches.begin() == open);
      CHECK(*pitches.rbegin() == open + 12);
   }
   for (const int position : ALL_POSITIONS)
   {
      for (const NoteOctave& note : noteOctavesForPosition(position))
      {
         const std::optional<int> fret = fretOfNote(note, position);
         REQUIRE(fret.has_value());
         CHECK((*fret == 0 ? position == 1 : (*fret >= position and *fret < position + 4)));
      }
   }
   CHECK_FALSE(fretOfNote({Note::E, 0}, 5).has_value());
}

TEST_CASE("every root and quality is spellable with single accidentals")
{
   CHECK(spelled(spellChord(Note::C, ChordQuality::DOMINANT_SEVENTH)) == "C E G Bb");
   CHECK(spelled(spellChord(Note::Fs, ChordQuality::AUGMENTED)) == "Gb Bb D");
   for (const Note root : ROOT_NOTES)
   {
      for (const ChordQuality quality : allChordQualities())
      {
         const std::vector<Note> notes = spellChord(root, quality);
         CHECK(static_cast<int>(notes.size()) == chordToneCount(quality));
         CHECK(toneIndex(notes.front()) == toneIndex(root));
      }
   }
}

TEST_CASE("chord voicings contain each chord tone once within the position")
{
   for (const Note root : ROOT_NOTES)
   {
      for (const ChordQuality quality : allChordQualities())
      {
         std::set<int> tones;
         for (const Note note : spellChord(root, quality))
         {
            tones.insert(toneIndex(note));
         }
         for (const int position : ALL_POSITIONS)
         {
            const std::array<int, 1> only_position = {position};
            for (const ChordSet& set :
                 generateChordSets(root, quality, only_position, ALL_STRINGS))
            {
               REQUIRE_FALSE(set.chords.empty());
               for (const Chord& chord : set.chords)
               {
                  std::set<int> voiced;
                  for (const NoteOctave& note : chord)
                  {
                     voiced.insert(toneIndex(note.note));
                     REQUIRE(fretOfNote(note, position).has_value());
                     REQUIRE(mapNoteToStaffIndex(note) >= 0);
                     REQUIRE(mapNoteToStaffIndex(note) <= MAX_STAFF_POSITION);
                  }
                  REQUIRE(chord.size() == tones.size());
                  REQUIRE(voiced == tones);
               }
            }
         }
      }
   }
   const std::array<int, 2> two_strings = {4, 5};
   CHECK(generateChordSets(Note::C, ChordQuality::MAJOR, ALL_POSITIONS, two_strings).empty());
}

TEST_CASE("fingerings and note places produce the right pitch")
{
   const std::vector<int> positions = {1, 5, 9};
   const std::vector<int> strings = {0, 1, 2, 3, 4, 5};
   for (const ChordQuality quality : allChordQualities())
   {
      for (const ChordSet& set : generateChordSets(Note::C, quality, positions, strings))
      {
         for (const Chord& chord : set.chords)
         {
            const std::vector<FretPlace> places = fingeringOf(chord, set);
            REQUIRE(places.size() == chord.size());
            for (std::size_t i = 0; i < chord.size(); ++i)
            {
               CHECK(places.at(i).fret >= 0);
               CHECK(pitchAtFret(places.at(i).string, places.at(i).fret)
                     == noteOctaveIndex(chord.at(i)));
               CHECK((places.at(i).fret > HIGHEST_FRET
                      or std::ranges::contains(placesOfNote(chord.at(i)), places.at(i))));
            }
         }
      }
   }
   CHECK(placesOfNote({Note::E, 0}) == std::vector{FretPlace{.string = 0, .fret = 0}});
   CHECK(placesOfNote({Note::E, 2}).size() == 3);
}

TEST_CASE("pitch names count octaves from C")
{
   CHECK(pitchName({Note::E, 0}) == "E2");
   CHECK(pitchName({Note::B, 0}) == "B2");
   CHECK(pitchName({Note::C, 0}) == "C3");
   CHECK(pitchName({Note::Ds, 0}) == "D#3");
   CHECK(pitchName({Note::Eb, 1}) == "Eb3");
   CHECK(pitchName({Note::E, 2}) == "E4");
}
