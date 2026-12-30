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
   // Shows where to play after a few seconds.
   bool fretboard_hint{true};
   // Offers the scales and chord qualities beyond the basic ones, see
   // BASIC_SCALE_COUNT.
   bool advanced{false};

   bool operator==(const Settings&) const = default;
};

// Unknown or invalid entries are ignored.
Settings readSettings(std::istream& in);
void writeSettings(std::ostream& out, const Settings& settings);
