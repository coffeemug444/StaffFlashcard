#include "intervals.hpp"

#include "bs_assert.hpp"
#include "music/fretboard.hpp"

#include <algorithm>
#include <optional>
#include <string>
#include <utility>

namespace
{

// How far apart the two frets may be, as in a fret position; an open string
// may go with any of the first four frets.
constexpr int MAX_FRET_DISTANCE = 3;
constexpr int MAX_FRET_WITH_OPEN = 4;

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
   // The root as given, then its other spellings, the usual ones first.
   std::vector<Note> candidates = spellingsOfTone(toneIndex(root));
   std::ranges::stable_partition(candidates, [](Note candidate) {
      return std::ranges::contains(ROOT_NOTES, candidate);
   });
   std::ranges::stable_partition(candidates, [&](Note candidate) { return candidate == root; });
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

bool isReachable(int lower_fret, int upper_fret)
{
   if (upper_fret < 0 or upper_fret > HIGHEST_FRET)
   {
      return false;
   }
   const auto [low, high] = std::minmax(lower_fret, upper_fret);
   return high - low <= MAX_FRET_DISTANCE or (low == 0 and high <= MAX_FRET_WITH_OPEN);
}

} // namespace

std::vector<ChordSet> generateIntervalSets(
   Note root,
   const Interval& interval,
   std::span<const int> root_strings)
{
   const Spelling spelling = spellInterval(root, interval);
   const std::string name =
      std::string{noteName(spelling.lower)} + " " + std::string{interval.name};
   const int root_tone = toneIndex(spelling.lower);

   std::vector<ChordSet> result;
   for (const int lower : root_strings)
   {
      bs_assert(lower >= 0 and lower < ROOT_STRING_COUNT, "Root string out of range");
      const int upper = lower + 1;
      std::vector<Chord> voicings;
      for (int lower_fret = 0; lower_fret <= HIGHEST_FRET; ++lower_fret)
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
         const int upper_fret = upper_pitch - pitchAtFret(upper, 0);
         const NoteOctave lower_note = noteAtIndex(lower_pitch, spelling.lower);
         const NoteOctave upper_note = noteAtIndex(upper_pitch, spelling.upper);
         if (isReachable(lower_fret, upper_fret) and isPlayableOnStaff(lower_note)
             and isPlayableOnStaff(upper_note))
         {
            voicings.push_back({lower_note, upper_note});
         }
      }
      if (not voicings.empty())
      {
         result.push_back({
            .name = name,
            .detail = "Root on the " + std::string{STRING_NAMES.at(lower)} + " string",
            .strings = {lower, upper},
            .chords = std::move(voicings),
         });
      }
   }
   return result;
}
