#include "appPaths.hpp"

#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <array>
#endif

namespace
{

std::filesystem::path executableDirectory()
{
#ifdef _WIN32
   std::array<wchar_t, 32768> buffer{}; // the longest path Windows supports
   const DWORD length =
      GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
   if (length > 0 and length < buffer.size())
   {
      return std::filesystem::path{buffer.data()}.parent_path();
   }
#else
   std::error_code error;
   const std::filesystem::path executable =
      std::filesystem::read_symlink("/proc/self/exe", error);
   if (not error)
   {
      return executable.parent_path();
   }
#endif
   return std::filesystem::current_path();
}

} // namespace

std::filesystem::path appFile(std::string_view name)
{
   static const std::filesystem::path directory = executableDirectory();
   return directory / name;
}
