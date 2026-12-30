#include "audio/noteDetector.hpp"
#include "game/practiceSession.hpp"
#include "music/fingering.hpp"
#include "music/musicXml.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <string>
#include <vector>

// Follows pieces that are "performed" by mixing the recorded notes of
// tests/samples (see recordingTests.cpp), each ringing on until the next note
// on its string.

namespace
{

using Steps = std::vector<std::vector<NoteOctave>>;

constexpr int FRETS_PER_STRING = 13;
constexpr int HIGHEST_SAMPLE_FRET = FRETS_PER_STRING - 1;
constexpr std::size_t SAMPLE_RATE = NoteDetector::SAMPLE_RATE;
constexpr std::size_t HOP_SAMPLES = SAMPLE_RATE / 20;
constexpr std::size_t FADE_SAMPLES = SAMPLE_RATE / 100;
constexpr double GAIN = 0.5;

const std::vector<std::int16_t>& sampleOf(FretPlace place)
{
   static_assert(std::endian::native == std::endian::little);
   static std::map<int, std::vector<std::int16_t>> loaded;
   const int index = (place.string * FRETS_PER_STRING) + place.fret;
   if (const auto it = loaded.find(index); it != loaded.end())
   {
      return it->second;
   }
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
         return loaded[index] = std::move(samples);
      }
      file.seekg(size + (size % 2), std::ios::cur);
   }
   FAIL("No audio data in " << path.string());
   return loaded[index];
}

// What is played when: the places of one step, and the seconds until the next.
struct Stroke
{
   std::vector<FretPlace> places;
   double seconds;
};

std::vector<std::int16_t> perform(const std::vector<Stroke>& strokes)
{
   // Each string's sound is mixed on its own, as a new note on it ends the one
   // before.
   std::array<std::vector<double>, STRING_COUNT> strings;
   std::size_t onset = SAMPLE_RATE / 2; // starts with silence
   for (const Stroke& stroke : strokes)
   {
      for (const FretPlace& place : stroke.places)
      {
         std::vector<double>& string = strings.at(place.string);
         // Fades out what still rings, and drops the rest of it.
         for (std::size_t i = 0; i < FADE_SAMPLES and onset + i < string.size(); ++i)
         {
            string.at(onset + i) *= 1.0 - (static_cast<double>(i) / FADE_SAMPLES);
         }
         string.resize(std::max(string.size(), onset), 0.0);
         string.resize(std::min(string.size(), onset + FADE_SAMPLES));

         const std::vector<std::int16_t>& sample = sampleOf(place);
         string.resize(std::max(string.size(), onset + sample.size()), 0.0);
         for (std::size_t i = 0; i < sample.size(); ++i)
         {
            string.at(onset + i) += GAIN * sample[i];
         }
      }
      onset += static_cast<std::size_t>(stroke.seconds * SAMPLE_RATE);
   }
   std::vector<double> mix(onset, 0.0);
   for (const std::vector<double>& string : strings)
   {
      mix.resize(std::max(mix.size(), string.size()), 0.0);
      for (std::size_t i = 0; i < string.size(); ++i)
      {
         mix.at(i) += string.at(i);
      }
   }
   mix.resize(mix.size() + SAMPLE_RATE, 0.0);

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

std::vector<Stroke> strokesFor(const Steps& steps, double seconds)
{
   std::vector<Stroke> strokes;
   for (const std::vector<FretPlace>& places : fingerSteps(steps))
   {
      REQUIRE_FALSE(places.empty());
      strokes.push_back({.places = places, .seconds = seconds});
   }
   return strokes;
}

struct Outcome
{
   bool finished;
   int reached; // the number of the step that is shown at the end
   int played;
   int missed;
};

// Plays the recording to a session of the piece, as the app does.
Outcome follow(const Steps& steps, const std::vector<std::int16_t>& recording)
{
   PracticeHistory history;
   PracticeSession session{1, history};
   const PracticeSession::TimePoint start{};
   session.start(
      Piece{
         .title = "",
         .key_signature = keySignatureForFifths(0),
         .steps = steps,
         .values = {},
         .bar_starts = {},
         .left_out = 0},
      start);

   NoteDetector detector;
   for (std::size_t begin = 0; begin + NoteDetector::WINDOW_SAMPLES <= recording.size();
        begin += HOP_SAMPLES)
   {
      const auto now = start
         + std::chrono::microseconds{
            std::uint64_t{begin + NoteDetector::WINDOW_SAMPLES} * 1'000'000 / SAMPLE_RATE};
      if (session.phase(now) != PracticeSession::Phase::PLAYING)
      {
         break;
      }
      const std::vector<NoteOctave> struck = detector.struckNotes(
         std::span{recording}.subspan(begin, NoteDetector::WINDOW_SAMPLES));
      session.handleDetection(struck, now, detector.louderNotes());
   }

   Outcome outcome{
      .finished = session.phase(start + std::chrono::hours{1})
         == PracticeSession::Phase::FINISHED,
      .reached = session.targetNumber(),
      .played = 0,
      .missed = 0,
   };
   for (const Answer& answer : session.answers())
   {
      ++(answer.mistake ? outcome.missed : outcome.played);
   }
   return outcome;
}

// The opening of Adelita: a melody over ringing bass notes, with chords.
const Steps ADELITA = {
   {{Note::E, 0}, {Note::E, 3}}, {{Note::Ds, 2}}, {{Note::C, 2}},
   {{Note::E, 2}, {Note::G, 2}}, {{Note::A, 0}, {Note::D, 2}}, {{Note::C, 2}},
   {{Note::Fs, 2}}, {{Note::C, 1}, {Note::E, 2}}, {{Note::B, 0}, {Note::C, 2}},
   {{Note::B, 2}}, {{Note::Ds, 1}}, {{Note::A, 1}, {Note::Ds, 1}, {Note::G, 2}},
   {{Note::E, 0}, {Note::Fs, 2}}, {{Note::E, 2}}, {{Note::B, 1}}, {{Note::E, 2}},
   {{Note::G, 2}}, {{Note::B, 2}}};

const Steps SCALE = {
   {{Note::C, 0}}, {{Note::D, 0}}, {{Note::E, 1}}, {{Note::F, 1}}, {{Note::G, 1}},
   {{Note::A, 1}}, {{Note::B, 1}}, {{Note::C, 1}}, {{Note::D, 1}}, {{Note::E, 2}},
   {{Note::F, 2}}, {{Note::G, 2}}};

} // namespace

TEST_CASE("a melody is followed at several speeds")
{
   for (const double seconds : {0.8, 0.5, 0.35, 0.25})
   {
      CAPTURE(seconds);
      const Outcome outcome = follow(SCALE, perform(strokesFor(SCALE, seconds)));
      CAPTURE(outcome.reached);
      // Played fast, a note may not be heard. The place is found again after
      // it, except within the last three steps: there are no three more to
      // show where the player is.
      CHECK((outcome.finished or (seconds < 0.5 and outcome.reached > std::ssize(SCALE) - 3)));
      CHECK(outcome.missed <= (seconds < 0.5 ? 1 : 0));
   }
}

TEST_CASE("a melody over ringing bass notes and chords is followed")
{
   const Outcome outcome = follow(ADELITA, perform(strokesFor(ADELITA, 0.8)));
   CHECK(outcome.finished);
   CHECK(outcome.played == std::ssize(ADELITA));
}

TEST_CASE("after notes that are not heard the place is found again")
{
   // Played faster, the open B string near the end is not found under the
   // third harmonic of the low E that rings on, and faster still an earlier
   // note is not. The follower waits there instead of guessing, and goes on
   // with the steps after it once three of them were heard.
   const Outcome found = follow(ADELITA, perform(strokesFor(ADELITA, 0.5)));
   CHECK(found.finished);
   CHECK(found.missed >= 1);
   CHECK(found.missed <= 3);
   // Too close to the end for that, it keeps waiting.
   const Outcome waiting = follow(ADELITA, perform(strokesFor(ADELITA, 0.35)));
   CHECK_FALSE(waiting.finished);
   CHECK(waiting.played >= waiting.reached - 2);
}

TEST_CASE("a ringing note does not move on by itself")
{
   std::vector<Stroke> strokes = strokesFor(SCALE, 0.5);
   strokes.resize(3);
   const Outcome outcome = follow(SCALE, perform(strokes));
   CHECK_FALSE(outcome.finished);
   CHECK(outcome.reached == 4);
   CHECK(outcome.played == 3);
}

TEST_CASE("a note that rings on is not taken for its repetition")
{
   // A3, B3 and A3 again, on two strings: the first A3 still rings when the
   // second one is due.
   const Steps steps = {{{Note::A, 1}}, {{Note::B, 1}}, {{Note::A, 1}}, {{Note::B, 1}}};
   std::vector<Stroke> strokes = strokesFor(steps, 0.5);
   REQUIRE(strokes.at(0).places.front().string != strokes.at(1).places.front().string);
   strokes.resize(2);
   const Outcome outcome = follow(steps, perform(strokes));
   CHECK_FALSE(outcome.finished);
   CHECK(outcome.reached == 3);
}

TEST_CASE("a note that is left out is passed over")
{
   std::vector<Stroke> strokes = strokesFor(SCALE, 0.5);
   strokes.erase(strokes.begin() + 3);
   const Outcome outcome = follow(SCALE, perform(strokes));
   CHECK(outcome.finished);
   CHECK(outcome.missed >= 1);
   CHECK(outcome.missed <= 2);
}

TEST_CASE("a wrong note in between does not lose the place")
{
   std::vector<Stroke> strokes = strokesFor(SCALE, 0.5);
   // A high F# that the piece does not have.
   strokes.insert(strokes.begin() + 5, {.places = {{.string = 5, .fret = 2}}, .seconds = 0.5});
   const Outcome outcome = follow(SCALE, perform(strokes));
   CHECK(outcome.finished);
   CHECK(outcome.played == std::ssize(SCALE));
}

TEST_CASE("wrong notes do not move on")
{
   // Major thirds, so that no note moved by the steps below is one of them.
   const Steps steps = {
      {{Note::E, 2}}, {{Note::Gs, 2}}, {{Note::C, 2}}, {{Note::Gs, 2}}, {{Note::E, 2}},
      {{Note::Gs, 2}}, {{Note::C, 2}}};
   // The right note is played first, so that there is a place to lose.
   const auto reached_with = [&](int semitones) {
      std::vector<Stroke> strokes = strokesFor(steps, 0.5);
      for (std::size_t i = 1; i < strokes.size(); ++i)
      {
         const int pitch = noteOctaveIndex(steps.at(i).front()) + semitones;
         std::vector<FretPlace> places = placesOfNote(noteAtIndex(pitch, chromaticNote((pitch + 7) % 12)));
         std::erase_if(places, [](FretPlace place) { return place.fret > HIGHEST_SAMPLE_FRET; });
         REQUIRE_FALSE(places.empty());
         strokes.at(i).places = {places.front()};
      }
      return follow(steps, perform(strokes)).reached;
   };

   CHECK(reached_with(0) == 7); // the piece itself ends on its last step
   CHECK(reached_with(1) == 2);
   CHECK(reached_with(-1) == 2);
   CHECK(reached_with(2) == 2);
   CHECK(reached_with(-5) == 2);
   CHECK(reached_with(-7) == 2);
   // Their second, third and fourth harmonics are the notes of the piece.
   CHECK(reached_with(-12) == 2);
   CHECK(reached_with(-19) == 2);
   CHECK(reached_with(-24) == 2);
}
