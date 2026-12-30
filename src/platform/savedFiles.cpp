#include "savedFiles.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <system_error>
#include <utility>

namespace
{

// The files of older versions, and the sections they became.
constexpr std::array<std::pair<std::string_view, std::string_view>, 4> OLD_FILES = {{
   {"settings.dat", saved::SETTINGS},
   {"saved_device.dat", saved::DEVICE},
   {"saved_selection.dat", saved::SELECTION},
   {"practice_history.dat", saved::HISTORY},
}};
constexpr std::string_view DEVICE_KEY = "name ";

// The name in a line like "[settings]", or nothing if it is not such a line.
std::optional<std::string_view> sectionName(std::string_view line)
{
   if (not line.empty() and line.back() == '\r')
   {
      line.remove_suffix(1);
   }
   if (line.size() < 3 or line.front() != '[' or line.back() != ']')
   {
      return std::nullopt;
   }
   const std::string_view name = line.substr(1, line.size() - 2);
   const bool is_name = std::ranges::all_of(
      name, [](char letter) { return (letter >= 'a' and letter <= 'z') or letter == '_'; });
   return is_name ? std::optional{name} : std::nullopt;
}

} // namespace

SavedData SavedData::read(std::istream& in)
{
   SavedData data;
   std::optional<std::string> name;
   std::string text;
   const auto finish = [&] {
      if (name.has_value())
      {
         data.set(*name, text);
      }
      text.clear();
   };
   for (std::string line; std::getline(in, line);)
   {
      if (const auto next = sectionName(line))
      {
         finish();
         name = std::string{*next};
      }
      else
      {
         text += line;
         text += '\n';
      }
   }
   finish();
   return data;
}

void SavedData::write(std::ostream& out) const
{
   for (const Section& section : m_sections)
   {
      out << (&section == &m_sections.front() ? "" : "\n") << '[' << section.name << "]\n"
          << section.text;
   }
}

std::string SavedData::section(std::string_view name) const
{
   const auto found = std::ranges::find(m_sections, name, &Section::name);
   return found != m_sections.end() ? found->text : std::string{};
}

void SavedData::set(std::string_view name, std::string_view text)
{
   // The empty lines at the end are what write() puts between the sections.
   const std::size_t last = text.find_last_not_of("\r\n");
   std::string trimmed{text.substr(0, last == std::string_view::npos ? 0 : last + 1)};
   if (not trimmed.empty())
   {
      trimmed += '\n';
   }
   const auto found = std::ranges::find(m_sections, name, &Section::name);
   if (found != m_sections.end())
   {
      found->text = std::move(trimmed);
   }
   else
   {
      m_sections.push_back({.name = std::string{name}, .text = std::move(trimmed)});
   }
}

SavedData loadSavedData(const std::filesystem::path& path)
{
   if (std::ifstream file{path})
   {
      return SavedData::read(file);
   }

   SavedData data;
   std::vector<std::filesystem::path> old_files;
   for (const auto& [file_name, section] : OLD_FILES)
   {
      const std::filesystem::path old_path = path.parent_path() / file_name;
      std::ifstream file{old_path};
      if (not file)
      {
         continue;
      }
      std::stringstream text;
      text << file.rdbuf();
      const bool is_device = section == saved::DEVICE and not text.str().empty();
      data.set(section, (is_device ? std::string{DEVICE_KEY} : std::string{}) + text.str());
      old_files.push_back(old_path);
   }
   if (not old_files.empty() and saveData(path, data))
   {
      for (const std::filesystem::path& old_path : old_files)
      {
         std::error_code error;
         std::filesystem::remove(old_path, error);
      }
   }
   return data;
}

bool saveData(const std::filesystem::path& path, const SavedData& data)
{
   std::filesystem::path temporary = path;
   temporary += ".tmp";
   {
      std::ofstream file{temporary};
      data.write(file);
      file.flush();
      if (not file)
      {
         std::cerr << "Could not write " << temporary.string() << '\n';
         return false;
      }
   }
   std::error_code error;
   std::filesystem::rename(temporary, path, error);
   if (error)
   {
      std::cerr << "Could not replace " << path.string() << ": " << error.message() << '\n';
      return false;
   }
   return true;
}
