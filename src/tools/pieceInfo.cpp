#include "music/musicXml.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

// Reads a MusicXML file as the app would and says what it found. With --steps
// it also lists what is to be played, one step per line.
int main(int argc, char** argv)
{
   bool list_steps = false;
   std::string path;
   for (int i = 1; i < argc; ++i)
   {
      const std::string argument = argv[i];
      if (argument == "--steps")
      {
         list_steps = true;
      }
      else
      {
         path = argument;
      }
   }
   if (path.empty())
   {
      std::cerr << "Usage: piece-info [--steps] FILE.musicxml\n";
      return EXIT_FAILURE;
   }

   std::ifstream file{path, std::ios::binary};
   if (not file)
   {
      std::cerr << "Could not open " << path << '\n';
      return EXIT_FAILURE;
   }
   std::stringstream text;
   text << file.rdbuf();
   const auto piece = readMusicXml(text.str());
   if (not piece.has_value())
   {
      std::cerr << piece.error() << '\n';
      return EXIT_FAILURE;
   }

   const std::size_t accidentals = piece->key_signature.positions.size();
   std::cout << (piece->title.empty() ? "Untitled" : piece->title) << ": "
             << piece->steps.size() << " steps to play, " << accidentals
             << (piece->key_signature.accidental == NoteModifier::FLAT ? " flat" : " sharp")
             << (accidentals == 1 ? "" : "s") << " in the key signature\n";
   if (piece->left_out > 0)
   {
      std::cout << piece->left_out
                << " notes outside the guitar's range were left out; they are probably "
                   "misread.\n";
   }
   if (list_steps)
   {
      for (const auto& step : piece->steps)
      {
         for (const NoteOctave& note : step)
         {
            std::cout << pitchName(note) << ' ';
         }
         std::cout << '\n';
      }
   }
   return EXIT_SUCCESS;
}
