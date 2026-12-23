#pragma once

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

   bool operator==(const Settings&) const = default;
};

// Unknown or invalid entries are ignored.
Settings readSettings(std::istream& in);
void writeSettings(std::ostream& out, const Settings& settings);
