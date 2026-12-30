#include "chords.hpp"

#include "bs_assert.hpp"
#include "music/fretboard.hpp"

#include <algorithm>
#include <array>
#include <optional>
#include <utility>

namespace
{

struct QualitySpec
{
   ChordQuality quality;
   std::string_view button_label;
   std::string_view name;
   int tone_count;
   std::array<Degree, 4> degrees; // only the first tone_count are used
};

// Ordered like the ChordQuality enum.
constexpr std::array<QualitySpec, 9> QUALITIES = {{
   {ChordQuality::MAJOR, "Major", "major", 3, {{{0, 0}, {2, 4}, {4, 7}}}},
   {ChordQuality::MINOR, "Minor", "minor", 3, {{{0, 0}, {2, 3}, {4, 7}}}},
   {ChordQuality::DIMINISHED, "Dim", "diminished", 3, {{{0, 0}, {2, 3}, {4, 6}}}},
   {ChordQuality::AUGMENTED, "Aug", "augmented", 3, {{{0, 0}, {2, 4}, {4, 8}}}},
   {ChordQuality::DOMINANT_SEVENTH, "Dom 7", "dominant 7th", 4,
    {{{0, 0}, {2, 4}, {4, 7}, {6, 10}}}},
   {ChordQuality::MAJOR_SEVENTH, "Maj 7", "major 7th", 4,
    {{{0, 0}, {2, 4}, {4, 7}, {6, 11}}}},
   {ChordQuality::MINOR_SEVENTH, "Min 7", "minor 7th", 4,
    {{{0, 0}, {2, 3}, {4, 7}, {6, 10}}}},
   {ChordQuality::HALF_DIMINISHED_SEVENTH, "Half-dim 7", "half-diminished 7th", 4,
    {{{0, 0}, {2, 3}, {4, 6}, {6, 10}}}},
   {ChordQuality::DIMINISHED_SEVENTH, "Dim 7", "diminished 7th", 4,
    {{{0, 0}, {2, 3}, {4, 6}, {6, 9}}}},
}};

constexpr auto QUALITY_ORDER = [] {
   std::array<ChordQuality, QUALITIES.size()> out{};
   std::ranges::transform(QUALITIES, out.begin(), &QualitySpec::quality);
   return out;
}();

const QualitySpec& specFor(ChordQuality quality)
{
   return QUALITIES.at(static_cast<std::size_t>(quality));
}

std::optional<std::vector<Note>> trySpellChord(Note root, ChordQuality quality)
{
   const QualitySpec& spec = specFor(quality);
   std::vector<Note> notes;
   for (const Degree& degree : std::span{spec.degrees}.first(spec.tone_count))
   {
      const std::optional<Note> note = spellDegree(root, degree);
      if (not note.has_value())
      {
         return std::nullopt;
      }
      notes.push_back(*note);
   }
   return notes;
}

// Every enharmonic spelling of the root, starting with the preferred one.
std::vector<Note> rootCandidates(Note root)
{
   std::vector<Note> candidates = spellingsOfTone(toneIndex(root));
   std::ranges::stable_partition(candidates, [](Note candidate) {
      return std::ranges::contains(ROOT_NOTES, candidate);
   });
   return candidates;
}

void collectCombinations(
   std::span<const int> available,
   std::size_t count,
   std::vector<int>& current,
   std::vector<std::vector<int>>& out)
{
   if (current.size() == count)
   {
      out.push_back(current);
      return;
   }
   for (std::size_t i = 0; i < available.size(); ++i)
   {
      current.push_back(available[i]);
      collectCombinations(available.subspan(i + 1), count, current, out);
      current.pop_back();
   }
}

// Players number strings from 1 (high e) to 6 (low E).
std::string stringSetLabel(std::span<const int> strings)
{
   std::string label;
   for (const int string : strings)
   {
      if (not label.empty())
      {
         label += '-';
      }
      label += std::to_string(STRING_COUNT - string);
   }
   return label;
}

// Extends the voicing by one string at a time, using each chord tone once.
void collectVoicings(
   std::span<const int> strings,
   std::span<const int> frets,
   const std::vector<Note>& unused_tones,
   Chord& current,
   std::vector<Chord>& out)
{
   if (strings.empty())
   {
      out.push_back(current);
      return;
   }
   for (const int fret : frets)
   {
      const int pitch = pitchAtFret(strings.front(), fret);
      const int tone = (pitch + toneIndex(Note::E)) % SEMITONES;
      const auto match = std::ranges::find(unused_tones, tone, toneIndex);
      if (match == unused_tones.end())
      {
         continue;
      }
      const NoteOctave note = noteAtIndex(pitch, *match);
      if (not isPlayableOnStaff(note))
      {
         continue;
      }
      std::vector<Note> remaining = unused_tones;
      std::erase(remaining, *match);
      current.push_back(note);
      collectVoicings(strings.subspan(1), frets, remaining, current, out);
      current.pop_back();
   }
}

} // namespace

std::vector<FretPlace> fingeringOf(const Chord& chord, const ChordSet& set)
{
   bs_assert(chord.size() == set.strings.size(), "The chord does not belong to the set");
   std::vector<FretPlace> places;
   for (std::size_t i = 0; i < chord.size(); ++i)
   {
      const int string = set.strings.at(i);
      places.push_back({
         .string = string,
         .fret = noteOctaveIndex(chord.at(i)) - pitchAtFret(string, 0),
      });
   }
   return places;
}

std::span<const ChordQuality> allChordQualities()
{
   return QUALITY_ORDER;
}

std::string_view chordQualityButtonLabel(ChordQuality quality)
{
   return specFor(quality).button_label;
}

std::string_view chordQualityName(ChordQuality quality)
{
   return specFor(quality).name;
}

int chordToneCount(ChordQuality quality)
{
   return specFor(quality).tone_count;
}

std::vector<Note> spellChord(Note root, ChordQuality quality)
{
   for (const Note candidate : rootCandidates(root))
   {
      if (std::optional<std::vector<Note>> notes = trySpellChord(candidate, quality))
      {
         return *std::move(notes);
      }
   }
   bs_assert(false, "Chord requires double sharps or flats");
   std::unreachable();
}

std::vector<ChordSet> generateChordSets(
   Note root,
   ChordQuality quality,
   std::span<const int> positions,
   std::span<const int> strings)
{
   const std::vector<Note> tones = spellChord(root, quality);
   const std::string name =
      std::string{noteName(tones.front())} + " " + std::string{chordQualityName(quality)};

   std::vector<std::vector<int>> string_sets;
   std::vector<int> current_strings;
   collectCombinations(strings, tones.size(), current_strings, string_sets);

   std::vector<ChordSet> result;
   for (const int position : positions)
   {
      const std::vector<int> frets = fretsInPosition(position);
      for (const std::vector<int>& string_set : string_sets)
      {
         std::vector<Chord> chords;
         Chord current;
         collectVoicings(string_set, frets, tones, current, chords);
         if (chords.empty())
         {
            continue;
         }
         result.push_back({
            .name = name,
            .detail = std::string{FRET_POSITION_NAMES.at(position - 1)} + " - "
                      + stringSetLabel(string_set),
            .strings = string_set,
            .chords = std::move(chords),
            .position = position,
         });
      }
   }
   return result;
}
