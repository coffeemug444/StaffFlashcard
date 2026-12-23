#include "audio/noteDetector.hpp"
#include "game/holdGesture.hpp"
#include "music/fretboard.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <limits>
#include <string>
#include <vector>

// Real electric guitar notes: samples/N.wav is fret N % 13 of string N / 13,
// counting strings from the low E. All files are 16-bit mono at 44.1 kHz.

namespace
{

constexpr int FRETS_PER_STRING = 13;
constexpr std::size_t HOP_SAMPLES = NoteDetector::SAMPLE_RATE / 20;
constexpr int GUESSES_TO_ADVANCE = 3;

struct Fingering
{
   int string;
   int fret;
};

std::vector<std::int16_t> loadSample(Fingering fingering)
{
   static_assert(std::endian::native == std::endian::little);
   const int index = (fingering.string * FRETS_PER_STRING) + fingering.fret;
   const std::filesystem::path path =
      std::filesystem::path{SAMPLE_DIRECTORY} / (std::to_string(index) + ".wav");
   std::ifstream file{path, std::ios::binary};
   REQUIRE_MESSAGE(file.good(), path.string());

   file.seekg(12); // RIFF header
   std::array<char, 4> id{};
   std::uint32_t size = 0;
   while (file.read(id.data(), id.size())
          and file.read(reinterpret_cast<char*>(&size), sizeof(size)))
   {
      if (std::string{id.data(), id.size()} == "data")
      {
         std::vector<std::int16_t> samples(size / sizeof(std::int16_t));
         file.read(reinterpret_cast<char*>(samples.data()), size);
         REQUIRE(file.good());
         return samples;
      }
      file.seekg(size + (size % 2), std::ios::cur);
   }
   FAIL("No audio data in " << path.string());
   return {};
}

// Approximates a strummed chord by adding up single notes.
std::vector<std::int16_t> mixSamples(const std::vector<Fingering>& fingerings)
{
   constexpr double GAIN = 0.6;
   std::vector<double> mix;
   for (const Fingering& fingering : fingerings)
   {
      const std::vector<std::int16_t> samples = loadSample(fingering);
      mix.resize(mix.empty() ? samples.size() : std::min(mix.size(), samples.size()));
      for (std::size_t i = 0; i < mix.size(); ++i)
      {
         mix[i] += GAIN * samples[i];
      }
   }
   using Limits = std::numeric_limits<std::int16_t>;
   std::vector<std::int16_t> out;
   out.reserve(mix.size());
   for (const double sample : mix)
   {
      out.push_back(static_cast<std::int16_t>(
         std::clamp<double>(sample, Limits::min(), Limits::max())));
   }
   return out;
}

std::vector<NoteOctave> notesOf(const std::vector<Fingering>& fingerings)
{
   std::vector<NoteOctave> notes;
   for (const auto& [string, fret] : fingerings)
   {
      const int pitch = pitchAtFret(string, fret);
      notes.push_back(noteAtIndex(pitch, chromaticNote((pitch + 7) % SEMITONES)));
   }
   return notes;
}

// Whether playing the recording would complete the target in the app.
bool completesTarget(
   std::span<const std::int16_t> recording,
   const std::vector<NoteOctave>& target)
{
   NoteDetector detector;
   int streak = 0;
   for (std::size_t start = 0; start + NoteDetector::WINDOW_SAMPLES <= recording.size();
        start += HOP_SAMPLES)
   {
      const std::vector<NoteOctave> detected =
         detector.analyse(recording.subspan(start, NoteDetector::WINDOW_SAMPLES), target).notes;
      if (detected.empty())
      {
         continue;
      }
      streak = pitchSet(detected) == pitchSet(target) ? streak + 1 : 0;
      if (streak == GUESSES_TO_ADVANCE)
      {
         return true;
      }
   }
   return false;
}

} // namespace

TEST_CASE("every recorded fret is recognised")
{
   for (int string = 0; string < STRING_COUNT; ++string)
   {
      for (int fret = 0; fret < FRETS_PER_STRING; ++fret)
      {
         CAPTURE(string);
         CAPTURE(fret);
         const Fingering fingering{.string = string, .fret = fret};
         CHECK(completesTarget(loadSample(fingering), notesOf({fingering})));
      }
   }
}

TEST_CASE("recorded chords with a low bass are recognised")
{
   const std::vector<std::vector<Fingering>> chords = {
      {{0, 0}, {1, 2}, {3, 1}}, // E major
      {{0, 0}, {1, 2}, {3, 0}}, // E minor
      {{0, 1}, {1, 3}, {3, 2}}, // F major
      {{0, 2}, {1, 4}, {3, 3}}, // F# major
      {{0, 3}, {1, 2}, {2, 0}}, // G major
   };
   for (const std::vector<Fingering>& chord : chords)
   {
      CAPTURE(chord.front().fret);
      CHECK(completesTarget(mixSamples(chord), notesOf(chord)));
   }
}

TEST_CASE("a note is recognised a twelfth above another chord note")
{
   // The upper note coincides with the lower one's third harmonic.
   const std::vector<std::vector<Fingering>> chords = {
      {{0, 8}, {1, 7}, {4, 8}},
      {{0, 6}, {1, 9}, {5, 9}},
      {{0, 8}, {3, 8}, {4, 8}},
   };
   for (const std::vector<Fingering>& chord : chords)
   {
      CAPTURE(chord.front().fret);
      CHECK(completesTarget(mixSamples(chord), notesOf(chord)));
   }
}

TEST_CASE("a recorded chord with a wrong note is rejected")
{
   const std::vector<Fingering> e_major = {{0, 0}, {1, 2}, {3, 1}};
   const std::vector<Fingering> e_minor = {{0, 0}, {1, 2}, {3, 0}};
   CHECK_FALSE(completesTarget(mixSamples(e_minor), notesOf(e_major)));
   CHECK_FALSE(completesTarget(mixSamples(e_major), notesOf(e_minor)));
}

TEST_CASE("only holding the open low E completes the hold gesture")
{
   const auto completes_hold = [](const Fingering& fingering,
                                  const std::vector<NoteOctave>& target) {
      // Played twice, because some recordings are too short for a hold.
      std::vector<std::int16_t> recording = loadSample(fingering);
      recording.append_range(loadSample(fingering));
      NoteDetector detector;
      HoldGesture gesture;
      HoldGesture::TimePoint now{};
      for (std::size_t start = 0; start + NoteDetector::WINDOW_SAMPLES <= recording.size();
           start += HOP_SAMPLES)
      {
         const Detection detection = detector.analyse(
            std::span{recording}.subspan(start, NoteDetector::WINDOW_SAMPLES), target);
         const bool low_e = detection.lone_note.has_value()
            and noteOctaveIndex(*detection.lone_note) == 0;
         if (gesture.update(low_e, now))
         {
            return true;
         }
         now += std::chrono::milliseconds{50};
      }
      return false;
   };

   const std::vector<NoteOctave> chord = {{Note::G, 1}, {Note::C, 1}, {Note::E, 2}};
   for (const std::vector<NoteOctave>& target : {std::vector<NoteOctave>{}, chord})
   {
      for (int string = 0; string < STRING_COUNT; ++string)
      {
         for (int fret = 0; fret < FRETS_PER_STRING; ++fret)
         {
            CAPTURE(string);
            CAPTURE(fret);
            CHECK(completes_hold({.string = string, .fret = fret}, target)
                  == (string == 0 and fret == 0));
         }
      }
   }
}
