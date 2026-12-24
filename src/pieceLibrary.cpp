#include "pieceLibrary.hpp"

#include "music/musicXml.hpp"
#include "platform/appPaths.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string_view>
#include <system_error>

namespace
{

constexpr std::string_view PIECE_DIRECTORY = "pieces";
constexpr std::array<std::string_view, 2> PIECE_EXTENSIONS = {".musicxml", ".xml"};
constexpr std::uintmax_t MAX_PIECE_BYTES = 32u * 1024u * 1024u;

} // namespace

std::vector<std::string> listPieces()
{
   const std::filesystem::path directory = appFile(PIECE_DIRECTORY);
   std::error_code error;
   std::filesystem::create_directories(directory, error);

   std::vector<std::string> files;
   for (std::filesystem::directory_iterator it{directory, error};
        not error and it != std::filesystem::directory_iterator{};
        it.increment(error))
   {
      std::string extension = it->path().extension().string();
      std::ranges::transform(extension, extension.begin(), [](unsigned char c) {
         return static_cast<char>(std::tolower(c));
      });
      if (it->is_regular_file(error)
          and std::ranges::contains(PIECE_EXTENSIONS, extension))
      {
         files.push_back(it->path().filename().string());
      }
   }
   std::ranges::sort(files);
   return files;
}

std::expected<Piece, std::string> loadPiece(const std::string& file_name)
{
   const std::filesystem::path path = appFile(PIECE_DIRECTORY) / file_name;
   std::error_code error;
   const std::uintmax_t size = std::filesystem::file_size(path, error);
   std::ifstream file{path, std::ios::binary};
   if (error or not file)
   {
      return std::unexpected{"Could not open " + file_name + "."};
   }
   if (size > MAX_PIECE_BYTES)
   {
      return std::unexpected{file_name + " is too large to be one piece."};
   }
   std::string text(static_cast<std::size_t>(size), '\0');
   file.read(text.data(), static_cast<std::streamsize>(text.size()));
   text.resize(static_cast<std::size_t>(file.gcount()));

   std::expected<Piece, std::string> piece = readMusicXml(text);
   if (piece.has_value())
   {
      piece->title = path.stem().string();
   }
   return piece;
}

std::optional<std::string> deletePiece(const std::string& file_name)
{
   std::error_code error;
   if (not std::filesystem::remove(appFile(PIECE_DIRECTORY) / file_name, error) or error)
   {
      return "Could not delete " + file_name + ".";
   }
   return std::nullopt;
}

std::expected<std::string, std::string> renamePiece(
   const std::string& file_name, const std::string& name)
{
   const std::filesystem::path directory = appFile(PIECE_DIRECTORY);
   const std::string renamed = name + std::filesystem::path{file_name}.extension().string();
   // A name is a name in the pieces folder, and nothing else.
   if (name.empty() or name.front() == '.'
       or std::filesystem::path{renamed}.filename().string() != renamed)
   {
      return std::unexpected{"That name cannot be used for a file."};
   }
   std::error_code error;
   if (std::filesystem::exists(directory / renamed, error))
   {
      return std::unexpected{"There is a piece with that name already."};
   }
   std::filesystem::rename(directory / file_name, directory / renamed, error);
   if (error)
   {
      return std::unexpected{"Could not rename " + file_name + "."};
   }
   return renamed;
}
