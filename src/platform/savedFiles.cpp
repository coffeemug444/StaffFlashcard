#include "savedFiles.hpp"

#include "platform/appPaths.hpp"

#include <filesystem>
#include <iostream>
#include <system_error>

void saveFile(std::string_view name, const std::function<void(std::ostream&)>& write)
{
   const std::filesystem::path path = appFile(name);
   std::filesystem::path temporary = path;
   temporary += ".tmp";
   {
      std::ofstream file{temporary};
      write(file);
      file.flush();
      if (not file)
      {
         std::cerr << "Could not write " << temporary.string() << '\n';
         return;
      }
   }
   std::error_code error;
   std::filesystem::rename(temporary, path, error);
   if (error)
   {
      std::cerr << "Could not replace " << path.string() << ": " << error.message() << '\n';
   }
}

std::ifstream openSavedFile(std::string_view name)
{
   if (not std::filesystem::exists(appFile(name)))
   {
      saveFile(name, [](std::ostream&) {});
   }
   return std::ifstream{appFile(name)};
}
