#include "app.hpp"
#include "pieceInfo.hpp"

#include <algorithm>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <span>
#include <string>
#include <vector>

int main(int argc, char** argv)
{
   try
   {
      const std::vector<std::string> arguments(argv + std::min(argc, 1), argv + argc);
      if (not arguments.empty() and arguments.front() == "--piece-info")
      {
         return printPieceInfo(std::span{arguments}.subspan(1));
      }
      App app;
      app.run();
   }
   catch (const std::exception& error)
   {
      std::cerr << "Staff flashcard: " << error.what() << '\n';
      return EXIT_FAILURE;
   }
   return EXIT_SUCCESS;
}
