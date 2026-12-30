#include "platform/savedFiles.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <sstream>

namespace
{

// An empty folder for one test, removed afterwards.
struct TemporaryFolder
{
   std::filesystem::path path;

   TemporaryFolder()
      : path{std::filesystem::temp_directory_path() / "staff_flashcard_saved_files_test"}
   {
      std::filesystem::remove_all(path);
      std::filesystem::create_directories(path);
   }
   ~TemporaryFolder() { std::filesystem::remove_all(path); }
   TemporaryFolder(const TemporaryFolder&) = delete;
   TemporaryFolder& operator=(const TemporaryFolder&) = delete;
};

void writeFile(const std::filesystem::path& path, std::string_view text)
{
   std::ofstream{path} << text;
}

} // namespace

TEST_CASE("saved sections survive a round trip")
{
   SavedData data;
   data.set(saved::SETTINGS, "theme paper\nsprint 0\n");
   data.set(saved::DEVICE, "name [Line] in");
   data.set(saved::SELECTION, "");
   data.set(saved::HISTORY, "item 1.5 3 0 A2 @E\n\nsession 2026-12-24 10 2 1 a\n\n\n");
   CHECK(data.section(saved::DEVICE) == "name [Line] in\n");
   CHECK(data.section(saved::SELECTION).empty());
   CHECK(data.section(saved::HISTORY) == "item 1.5 3 0 A2 @E\n\nsession 2026-12-24 10 2 1 a\n");
   CHECK(data.section("unknown").empty());

   std::stringstream file;
   data.write(file);
   const SavedData read = SavedData::read(file);
   CHECK(read == data);

   // Writing it again changes nothing: the file does not grow.
   std::stringstream again;
   read.write(again);
   CHECK(again.str() == file.str());
}

TEST_CASE("setting a section replaces it and keeps the others")
{
   std::istringstream file{"stray line\n[settings]\ntheme paper\n\n[future_thing]\nx 1\n"};
   SavedData data = SavedData::read(file);
   data.set(saved::SETTINGS, "theme night\n");
   CHECK(data.section(saved::SETTINGS) == "theme night\n");
   CHECK(data.section("future_thing") == "x 1\n");
}

TEST_CASE("the separate files of older versions become one file")
{
   const TemporaryFolder folder;
   const std::filesystem::path path = folder.path / "staff_flashcard.dat";
   CHECK(loadSavedData(path) == SavedData{});
   CHECK(not std::filesystem::exists(path));

   writeFile(folder.path / "settings.dat", "theme paper\n");
   writeFile(folder.path / "saved_device.dat", "USB Audio Codec");
   writeFile(folder.path / "practice_history.dat", "item 1.5 3 0 A2 @E\n");

   const SavedData data = loadSavedData(path);
   CHECK(data.section(saved::SETTINGS) == "theme paper\n");
   CHECK(data.section(saved::DEVICE) == "name USB Audio Codec\n");
   CHECK(data.section(saved::SELECTION).empty());
   CHECK(data.section(saved::HISTORY) == "item 1.5 3 0 A2 @E\n");

   CHECK(std::filesystem::exists(path));
   CHECK(not std::filesystem::exists(folder.path / "settings.dat"));
   CHECK(not std::filesystem::exists(folder.path / "saved_device.dat"));
   CHECK(not std::filesystem::exists(folder.path / "practice_history.dat"));
   CHECK(loadSavedData(path) == data);
}

TEST_CASE("the one file wins over files of older versions")
{
   const TemporaryFolder folder;
   const std::filesystem::path path = folder.path / "staff_flashcard.dat";
   SavedData data;
   data.set(saved::SETTINGS, "theme night\n");
   CHECK(saveData(path, data));
   writeFile(folder.path / "settings.dat", "theme paper\n");

   CHECK(loadSavedData(path) == data);
   CHECK(std::filesystem::exists(folder.path / "settings.dat"));
}
