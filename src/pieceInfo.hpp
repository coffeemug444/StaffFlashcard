#pragma once

#include <span>
#include <string>

// What `StaffFlashcard --piece-info [--steps] FILE` does, without opening a
// window: reads a MusicXML file as the app would and prints what it found.
// With --steps it also lists what is to be played, one step per line. Returns
// the exit code. tools/scan_to_piece.py uses it to report on an import.
int printPieceInfo(std::span<const std::string> arguments);
