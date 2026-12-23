#include "audio/noteDetector.hpp"
#include "game/practiceSession.hpp"
#include "music/musicXml.hpp"

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <format>
#include <fstream>
#include <iostream>
#include <iterator>
#include <span>
#include <sstream>
#include <string>
#include <vector>

// Follows a piece through a recording as the app would, and says when it
// moved on and what it heard. For working on the detection with real playing:
// a WAV file, or what the app wrote with STAFF_RECORD set. Both have to be
// 16-bit samples at 44.1 kHz.

namespace
{

// Mono samples from a WAV file, or from samples without a header.
std::vector<std::int16_t> loadSamples(const std::string& path)
{
   std::ifstream file{path, std::ios::binary};
   const std::vector<char> bytes{std::istreambuf_iterator<char>{file}, {}};
   std::size_t offset = 0;
   std::size_t channels = 1;
   if (bytes.size() > 12 and std::memcmp(bytes.data(), "RIFF", 4) == 0)
   {
      offset = 12;
      while (offset + 8 <= bytes.size())
      {
         std::uint32_t size = 0;
         std::memcpy(&size, &bytes[offset + 4], sizeof(size));
         if (std::memcmp(&bytes[offset], "fmt ", 4) == 0 and offset + 12 <= bytes.size())
         {
            std::uint16_t count = 1;
            std::memcpy(&count, &bytes[offset + 10], sizeof(count));
            channels = std::max<std::size_t>(count, 1);
         }
         offset += 8;
         if (std::memcmp(&bytes[offset - 8], "data", 4) == 0)
         {
            break;
         }
         offset += size + (size % 2);
      }
   }

   std::vector<std::int16_t> samples;
   const std::size_t frame = channels * sizeof(std::int16_t);
   for (; offset + frame <= bytes.size(); offset += frame)
   {
      int sum = 0;
      for (std::size_t channel = 0; channel < channels; ++channel)
      {
         std::int16_t sample = 0;
         std::memcpy(&sample, &bytes[offset + (channel * sizeof(sample))], sizeof(sample));
         sum += sample;
      }
      samples.push_back(static_cast<std::int16_t>(sum / static_cast<int>(channels)));
   }
   return samples;
}

std::string namesOf(std::span<const NoteOctave> notes)
{
   std::string names;
   for (const NoteOctave& note : notes)
   {
      names += (names.empty() ? "" : " ") + pitchName(note);
   }
   return names;
}

} // namespace

int main(int argc, char** argv)
{
   bool show_all = false;
   std::vector<std::string> paths;
   for (int i = 1; i < argc; ++i)
   {
      const std::string argument = argv[i];
      if (argument == "--all")
      {
         show_all = true;
      }
      else
      {
         paths.push_back(argument);
      }
   }
   if (paths.size() != 2)
   {
      std::cerr << "Usage: follow-recording [--all] PIECE.musicxml RECORDING\n"
                   "--all also lists the notes that were heard without moving on.\n";
      return EXIT_FAILURE;
   }

   std::ifstream file{paths.at(0), std::ios::binary};
   std::stringstream text;
   text << file.rdbuf();
   auto piece = readMusicXml(text.str());
   if (not piece)
   {
      std::cerr << piece.error() << '\n';
      return EXIT_FAILURE;
   }
   const std::vector<std::int16_t> samples = loadSamples(paths.at(1));

   constexpr std::size_t HOP_SAMPLES = NoteDetector::SAMPLE_RATE / 20;
   PracticeHistory history;
   PracticeSession session{1, history};
   const PracticeSession::TimePoint start{};
   session.start(std::move(*piece), start);
   NoteDetector detector;
   for (std::size_t begin = 0; begin + NoteDetector::WINDOW_SAMPLES <= samples.size();
        begin += HOP_SAMPLES)
   {
      const double seconds = static_cast<double>(begin + NoteDetector::WINDOW_SAMPLES)
         / static_cast<double>(NoteDetector::SAMPLE_RATE);
      const auto now = start
         + std::chrono::duration_cast<PracticeSession::TimePoint::duration>(
            std::chrono::duration<double>{seconds});
      if (session.phase(now) != PracticeSession::Phase::PLAYING)
      {
         break;
      }
      const std::vector<NoteOctave> struck = detector.struckNotes(
         std::span{samples}.subspan(begin, NoteDetector::WINDOW_SAMPLES));
      if (struck.empty() and detector.louderNotes().empty())
      {
         continue;
      }
      const int step = session.targetNumber();
      const std::string wanted = namesOf(session.target());
      const std::size_t answered = session.answers().size();
      session.handleDetection(struck, now, detector.louderNotes());
      const std::size_t left = session.answers().size() - answered;
      // A second note of a step may only have got louder.
      const std::string heard = struck.empty()
         ? "(" + namesOf(detector.louderNotes()) + ")" : namesOf(struck);
      if (left > 0)
      {
         const bool passed_over = session.answers().at(answered).mistake;
         std::cout << std::format(
            "{:7.2f}  step {:3}  {:<12} heard {}{}\n",
            seconds,
            step,
            wanted,
            heard,
            passed_over ? "  (passed over, and went on)" : "");
      }
      else if (show_all and not struck.empty())
      {
         std::cout << std::format(
            "{:7.2f}            {:<12} heard {}\n", seconds, "(" + wanted + ")", namesOf(struck));
      }
   }

   const bool finished =
      session.phase(start + std::chrono::hours{24}) == PracticeSession::Phase::FINISHED;
   std::cout << (finished ? std::string{"Finished the piece.\n"}
                          : std::format(
                               "Ended on step {}: {}\n",
                               session.targetNumber(),
                               namesOf(session.target())));
   return EXIT_SUCCESS;
}
