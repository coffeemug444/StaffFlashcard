#include "pieceInfo.hpp"

#include "music/musicXml.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

int printPieceInfo(std::span<const std::string> arguments)
{
   bool list_steps = false;
   std::string path;
   for (const std::string& argument : arguments)
   {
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
      std::cerr << "Usage: StaffFlashcard --piece-info [--steps] FILE.musicxml\n";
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
