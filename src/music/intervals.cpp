#include "intervals.hpp"

#include "bs_assert.hpp"
#include "music/fretboard.hpp"

#include <algorithm>
#include <optional>
#include <string>
#include <utility>

namespace
{

// With more strings between them, the notes are too hard to play together.
constexpr int MAX_STRING_DISTANCE = 2;

// On the low E string, notes a semitone apart are too close in frequency for
// the note detector to tell one of them from both.
constexpr int LOWEST_SEMITONE_PITCH = 5; // the open A string

struct Spelling
{
   Note lower;
   Note upper;
};

Spelling spellInterval(Note root, const Interval& interval)
{
   std::vector<Note> candidates = spellingsOfTone(toneIndex(root));
   std::ranges::stable_partition(candidates, [](Note candidate) {
      return std::ranges::contains(ROOT_NOTES, candidate);
   });
   for (const Note candidate : candidates)
   {
      if (const std::optional<Note> upper = spellDegree(candidate, interval.degree))
      {
         return {.lower = candidate, .upper = *upper};
      }
   }
   bs_assert(false, "Interval requires double sharps or flats");
   std::unreachable();
}

std::string stringPairLabel(int lower, int upper)
{
   // Players number strings from 1 (high e) to 6 (low E).
   return std::to_string(STRING_COUNT - lower) + "-" + std::to_string(STRING_COUNT - upper);
}

} // namespace

std::vector<ChordSet> generateIntervalSets(
   Note root,
   const Interval& interval,
   std::span<const int> positions)
{
   const Spelling spelling = spellInterval(root, interval);
   const std::string name =
      std::string{noteName(spelling.lower)} + " " + std::string{interval.name};
   const int root_tone = toneIndex(spelling.lower);

   std::vector<ChordSet> result;
   for (const int position : positions)
   {
      const std::vector<int> frets = fretsInPosition(position);
      for (int lower = 0; lower < STRING_COUNT; ++lower)
      {
         for (int upper = lower + 1;
              upper < STRING_COUNT and upper - lower <= MAX_STRING_DISTANCE;
              ++upper)
         {
            std::vector<Chord> voicings;
            for (const int lower_fret : frets)
            {
               const int lower_pitch = pitchAtFret(lower, lower_fret);
               if ((lower_pitch + toneIndex(Note::E)) % SEMITONES != root_tone)
               {
                  continue;
               }
               if (interval.degree.semitones == 1 and lower_pitch < LOWEST_SEMITONE_PITCH)
               {
                  continue;
               }
               const int upper_pitch = lower_pitch + interval.degree.semitones;
               const bool reachable = std::ranges::any_of(frets, [&](int fret) {
                  return pitchAtFret(upper, fret) == upper_pitch;
               });
               const NoteOctave lower_note = noteAtIndex(lower_pitch, spelling.lower);
               const NoteOctave upper_note = noteAtIndex(upper_pitch, spelling.upper);
               if (reachable and isPlayableOnStaff(lower_note)
                   and isPlayableOnStaff(upper_note))
               {
                  voicings.push_back({lower_note, upper_note});
               }
            }
            if (not voicings.empty())
            {
               result.push_back({
                  .name = name,
                  .detail = std::string{FRET_POSITION_NAMES.at(position - 1)} + " - "
                            + stringPairLabel(lower, upper),
                  .strings = {lower, upper},
                  .chords = std::move(voicings),
               });
            }
         }
      }
   }
   return result;
}
