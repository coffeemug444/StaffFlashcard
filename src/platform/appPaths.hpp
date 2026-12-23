#pragma once

#include <filesystem>
#include <string_view>

// The path of a file that lives next to the executable, regardless of the
// current working directory.
std::filesystem::path appFile(std::string_view name);
