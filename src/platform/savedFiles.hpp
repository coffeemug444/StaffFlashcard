#pragma once

#include <filesystem>
#include <iosfwd>
#include <string>
#include <string_view>
#include <vector>

// Everything the app keeps between runs, in one file next to the executable.
// The file is made of sections: a line with the section's name in square
// brackets, and then its text. What the text means is up to whoever reads the
// section. No line of a text may itself be a name in square brackets.
class SavedData
{
public:
   static SavedData read(std::istream& in);
   void write(std::ostream& out) const;

   // The text of a section, with a line break after its last line; empty if
   // there is no such section.
   std::string section(std::string_view name) const;
   void set(std::string_view name, std::string_view text);

   bool operator==(const SavedData&) const = default;

private:
   struct Section
   {
      std::string name;
      std::string text;

      bool operator==(const Section&) const = default;
   };

   // In the order of the file. Sections that this version does not know are
   // kept.
   std::vector<Section> m_sections;
};

namespace saved
{
constexpr std::string_view SETTINGS = "settings";
// One line: "name ", and then the name of the audio input.
constexpr std::string_view DEVICE = "device";
constexpr std::string_view SELECTION = "selection";
constexpr std::string_view HISTORY = "history";
} // namespace saved

// Reads the file, or nothing if there is none. Older versions kept each
// section in a file of its own: if those are there instead, they are read,
// written as the one file and removed.
SavedData loadSavedData(const std::filesystem::path& path);

// Writes a new file and then puts it in the place of the old one, so that a
// crash while writing cannot damage what was saved before. A failure is only
// logged, and returns false: it is not worth interrupting practice for.
bool saveData(const std::filesystem::path& path, const SavedData& data);
