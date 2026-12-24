#pragma once

#include <fstream>
#include <functional>
#include <iosfwd>
#include <string_view>

// The files next to the executable that the app keeps between runs.

// Writes a new file and then puts it in the place of the old one, so that a
// crash while writing cannot damage what was saved before. A failure is only
// logged: it is not worth interrupting practice for.
void saveFile(std::string_view name, const std::function<void(std::ostream&)>& write);

// Opens a saved file to read it, and creates an empty one if there is none
// yet.
std::ifstream openSavedFile(std::string_view name);
