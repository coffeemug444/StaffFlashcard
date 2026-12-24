#pragma once

#include "music/piece.hpp"

#include <expected>
#include <optional>
#include <string>
#include <vector>

// The pieces to play: the MusicXML files in the pieces folder next to the
// executable. A piece is named by its file name.

// The files in the folder, sorted. The folder is created if it is missing.
std::vector<std::string> listPieces();

// Reads a piece, or returns why it cannot be played. Its title is the file
// name without the extension, which can be changed in the list, and not what
// the file calls itself.
std::expected<Piece, std::string> loadPiece(const std::string& file_name);

// Removes the file. Returns what went wrong, if anything did.
std::optional<std::string> deletePiece(const std::string& file_name);

// Gives the file another name, which comes without an extension. Returns the
// new file name, or what went wrong.
std::expected<std::string, std::string> renamePiece(
   const std::string& file_name, const std::string& name);
