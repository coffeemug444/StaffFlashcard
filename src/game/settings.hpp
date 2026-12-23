#pragma once

#include "game/exercise.hpp"

#include <cstdint>
#include <iosfwd>

enum class ThemeName : std::uint8_t
{
   NIGHT,
   PAPER
};

// Preferences that are not tied to one exercise.
struct Settings
{
   ThemeName theme{ThemeName::NIGHT};
   PracticeOptions practice;

   bool operator==(const Settings&) const = default;
};

// Unknown or invalid entries are ignored.
Settings readSettings(std::istream& in);
void writeSettings(std::ostream& out, const Settings& settings);
