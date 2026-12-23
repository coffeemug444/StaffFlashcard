#pragma once

#include "game/exercise.hpp"

#include <cstdint>
#include <iosfwd>

enum class ThemeName : std::uint8_t
{
   NIGHT,
   PAPER
};

// Prototypes on the practice screen.
struct EffectSettings
{
   bool reacting_notes{false};
   bool lock_on_ring{false};
   bool streak_heat{false};
   bool live_string{false};

   bool operator==(const EffectSettings&) const = default;
};

// Preferences that are not tied to one exercise.
struct Settings
{
   ThemeName theme{ThemeName::NIGHT};
   PracticeOptions practice;
   EffectSettings effects{};

   bool operator==(const Settings&) const = default;
};

// Unknown or invalid entries are ignored.
Settings readSettings(std::istream& in);
void writeSettings(std::ostream& out, const Settings& settings);
