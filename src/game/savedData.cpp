#include "savedData.hpp"

#include <algorithm>
#include <istream>
#include <optional>
#include <ostream>
#include <utility>

namespace
{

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
