#include "app.hpp"

#include <cstdlib>
#include <exception>
#include <iostream>

int main()
{
   try
   {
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
