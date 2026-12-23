#pragma once

#include "game/exercise.hpp"

#include <cstdint>
#include <iosfwd>
#include <optional>

enum class ThemeName : std::uint8_t
{
   NIGHT,
   PAPER
};

// Where the window was when it was not fullscreen, in screen pixels.
struct WindowPlacement
{
   int x{0};
   int y{0};
   unsigned width{0};
   unsigned height{0};

   bool operator==(const WindowPlacement&) const = default;
};

// Preferences that are not tied to one exercise.
struct Settings
{
   ThemeName theme{ThemeName::NIGHT};
   PracticeOptions practice;
   // Empty until the window was closed once.
   std::optional<WindowPlacement> window{};
   bool fullscreen{false};
   // Offers the scales and chord qualities beyond the basic ones, see
   // BASIC_SCALE_COUNT.
   bool advanced{false};

   bool operator==(const Settings&) const = default;
};

// Unknown or invalid entries are ignored.
Settings readSettings(std::istream& in);
void writeSettings(std::ostream& out, const Settings& settings);
