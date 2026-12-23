#include "audio/noteDetector.hpp"
#include "music/chords.hpp"
#include "music/fretboard.hpp"
#include "music/intervals.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <string>

namespace
{

// A plucked-string-like tone: a fundamental and four weaker partials.
std::vector<std::int16_t> synthesise(std::span<const NoteOctave> notes, double cents = 0.0)
{
   constexpr std::array PARTIALS = {1.0, 0.45, 0.30, 0.20, 0.12};
   constexpr double AMPLITUDE = 2500.0;
   std::vector<double> mix(NoteDetector::WINDOW_SAMPLES, 0.0);
   for (const NoteOctave& note : notes)
   {
      const int pitch = noteOctaveIndex(note);
      const double frequency = 55.0 * std::exp2((pitch + 7 + (cents / 100.0)) / 12.0);
      for (std::size_t partial = 0; partial < PARTIALS.size(); ++partial)
      {
         const double omega = 2.0 * std::numbers::pi * frequency
            * static_cast<double>(partial + 1) / NoteDetector::SAMPLE_RATE;
         for (std::size_t i = 0; i < mix.size(); ++i)
         {
            mix[i] += AMPLITUDE * PARTIALS.at(partial)
               * std::sin((omega * static_cast<double>(i)) + pitch);
         }
      }
   }
   std::vector<std::int16_t> out;
   out.reserve(mix.size());
   for (const double sample : mix)
   {
      out.push_back(static_cast<std::int16_t>(std::clamp(sample, -32768.0, 32767.0)));
   }
   return out;
}

std::string describe(std::span<const NoteOctave> notes)
{
   std::string out;
   for (const NoteOctave& note : notes)
   {
      out += std::string{noteName(note.note)} + std::to_string(note.octave) + ' ';
   }
   return out;
}

std::vector<NoteOctave> detectStable(
   std::span<const NoteOctave> played,
   std::span<const NoteOctave> target,
   double cents = 0.0)
{
   const std::vector<std::int16_t> window = synthesise(played, cents);
   NoteDetector detector;
   detector.analyse(window, target);
   detector.analyse(window, target);
   return detector.analyse(window, target);
}

} // namespace

TEST_CASE("silence is not a note")
{
   const std::vector<std::int16_t> silence(NoteDetector::WINDOW_SAMPLES, 0);
   NoteDetector detector;
   CHECK(detector.analyse(silence, {}).empty());
}

TEST_CASE("single notes are detected with their octave across the fretboard")
{
   for (int pitch = 0; pitch <= 36; ++pitch)
   {
      const NoteOctave note = noteAtIndex(pitch, chromaticNote((pitch + 7) % 12));
      const std::array played = {note};
      NoteDetector detector;
      const std::vector<NoteOctave> detected = detector.analyse(synthesise(played), played);
      CHECK_MESSAGE(detected == std::vector{note}, describe(played));
   }
}

TEST_CASE("chords on the low strings do not produce phantom neighbours")
{
   const std::vector<Chord> chords = {
      {{Note::E, 0}, {Note::B, 0}, {Note::Gs, 1}},
      {{Note::F, 0}, {Note::C, 0}, {Note::A, 1}},
      {{Note::Fs, 0}, {Note::Cs, 0}, {Note::As, 1}},
      {{Note::G, 0}, {Note::B, 0}, {Note::D, 0}},
   };
   for (const Chord& chord : chords)
   {
      for (const double cents : {-10.0, 0.0, 10.0})
      {
         CAPTURE(describe(chord));
         CAPTURE(cents);
         CHECK(describe(detectStable(chord, chord, cents)) == describe(chord));
      }
   }
}

TEST_CASE("a wrong neighbouring note is still reported")
{
   const Chord target = {{Note::E, 0}, {Note::B, 0}, {Note::Gs, 1}};
   const Chord played = {{Note::F, 0}, {Note::B, 0}, {Note::Gs, 1}};
   const std::vector<NoteOctave> detected = detectStable(played, target);
   CHECK(std::ranges::contains(detected, NoteOctave{Note::F, 0}));
}

TEST_CASE("a chord is reported only once it is stable")
{
   const Chord chord = {{Note::G, 1}, {Note::C, 1}, {Note::E, 2}};
   const std::vector<std::int16_t> window = synthesise(chord);
   NoteDetector detector;
   CHECK(detector.analyse(window, chord).empty());
   CHECK(detector.analyse(window, chord).empty());
   CHECK_FALSE(detector.analyse(window, chord).empty());
   detector.reset();
   CHECK(detector.analyse(window, chord).empty());
}

TEST_CASE("intervals are recognised in every position")
{
   constexpr std::array<int, 9> POSITIONS = {1, 2, 3, 4, 5, 6, 7, 8, 9};
   int total = 0;
   int missed = 0;
   for (const Note root : ROOT_NOTES)
   {
      for (const Interval& interval : INTERVALS)
      {
         for (const ChordSet& set : generateIntervalSets(root, interval, POSITIONS))
         {
            for (const Chord& chord : set.chords)
            {
               ++total;
               if (pitchSet(detectStable(chord, chord)) != pitchSet(chord))
               {
                  ++missed;
                  MESSAGE("missed " << set.name << " " << set.detail << ": " << describe(chord));
               }
            }
         }
      }
   }
   CHECK(total > 500);
   CHECK(missed == 0);
}

TEST_CASE("one note of an interval is not taken for both")
{
   constexpr std::array<int, 9> POSITIONS = {1, 2, 3, 4, 5, 6, 7, 8, 9};
   int total = 0;
   int fooled = 0;
   for (const Note root : ROOT_NOTES)
   {
      for (const Interval& interval : INTERVALS)
      {
         for (const ChordSet& set : generateIntervalSets(root, interval, POSITIONS))
         {
            for (const Chord& chord : set.chords)
            {
               for (const NoteOctave& alone : chord)
               {
                  ++total;
                  const std::array played = {alone};
                  if (pitchSet(detectStable(played, chord)) == pitchSet(chord))
                  {
                     ++fooled;
                     MESSAGE("fooled by " << describe(played) << "for " << set.name << " "
                                          << set.detail);
                  }
               }
            }
         }
      }
   }
   CHECK(total > 1000);
   CHECK(fooled == 0);
}
