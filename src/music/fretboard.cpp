#include "fretboard.hpp"

#include "bs_assert.hpp"

namespace
{

constexpr int FRETS_PER_POSITION = 4;

constexpr std::array<NoteOctave, STRING_COUNT> OPEN_STRINGS = {{
   {Note::E, 0}, {Note::A, 0}, {Note::D, 0}, {Note::G, 1}, {Note::B, 1}, {Note::E, 2},
}};

void appendSpellings(std::vector<NoteOctave>& out, int pitch)
{
   // Absolute pitches count from E, pitch classes from A.
   const int tone = (pitch + toneIndex(Note::E)) % SEMITONES;
   for (const Note spelling : spellingsOfTone(tone))
   {
      const NoteOctave note = noteAtIndex(pitch, spelling);
      if (isPlayableOnStaff(note))
      {
         out.push_back(note);
      }
   }
}

} // namespace

int pitchAtFret(int string, int fret)
{
   bs_assert(string >= 0 and string < STRING_COUNT, "String out of range");
   bs_assert(fret >= 0, "Fret out of range");
   return noteOctaveIndex(OPEN_STRINGS.at(string)) + fret;
}

std::vector<int> fretsInPosition(int position)
{
   bs_assert(position >= 1, "Position out of range");
   std::vector<int> frets;
   if (position == 1)
   {
      frets.push_back(0);
   }
   for (int fret = position; fret < position + FRETS_PER_POSITION; ++fret)
   {
      frets.push_back(fret);
   }
   return frets;
}

std::optional<int> fretOfNote(NoteOctave note, int position)
{
   const int pitch = noteOctaveIndex(note);
   for (const int fret : fretsInPosition(position))
   {
      for (int string = 0; string < STRING_COUNT; ++string)
      {
         if (pitchAtFret(string, fret) == pitch)
         {
            return fret;
         }
      }
   }
   return std::nullopt;
}

std::vector<FretPlace> placesOfNote(NoteOctave note)
{
   std::vector<FretPlace> places;
   for (int string = 0; string < STRING_COUNT; ++string)
   {
      const int fret = noteOctaveIndex(note) - pitchAtFret(string, 0);
      if (fret >= 0 and fret <= HIGHEST_FRET)
      {
         places.push_back({.string = string, .fret = fret});
      }
   }
   return places;
}

std::vector<NoteOctave> noteOctavesForString(int string)
{
   std::vector<NoteOctave> out;
   for (int fret = 0; fret <= HIGHEST_FRET; ++fret)
   {
      appendSpellings(out, pitchAtFret(string, fret));
   }
   return out;
}

std::vector<NoteOctave> noteOctavesForPosition(int position)
{
   std::vector<NoteOctave> out;
   for (int string = 0; string < STRING_COUNT; ++string)
   {
      for (const int fret : fretsInPosition(position))
      {
         if (fret == 0)
         {
            out.push_back(OPEN_STRINGS.at(string));
         }
         else
         {
            appendSpellings(out, pitchAtFret(string, fret));
         }
      }
   }
   return out;
}
