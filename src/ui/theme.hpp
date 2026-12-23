#pragma once

#include <SFML/Graphics/Color.hpp>

namespace theme
{

// Muted slate/indigo palette with restrained violet accents.
inline constexpr sf::Color BACKGROUND{14, 12, 28};
inline constexpr sf::Color PANEL_FILL{20, 19, 42};
inline constexpr sf::Color PANEL_OUTLINE{54, 58, 104};

inline constexpr sf::Color TEXT_PRIMARY{236, 239, 252};
inline constexpr sf::Color TEXT_SECONDARY{156, 166, 206};
inline constexpr sf::Color TEXT_MUTED{116, 124, 162};
inline constexpr sf::Color TEXT_DISABLED{96, 102, 134};
inline constexpr sf::Color TEXT_ERROR{255, 150, 140};

inline constexpr sf::Color DISABLED_FILL{28, 30, 48};
inline constexpr sf::Color DISABLED_OUTLINE{54, 58, 84};

struct Palette
{
   sf::Color fill;
   sf::Color outline;
   sf::Color hover_fill;
   sf::Color hover_outline;
   sf::Color pressing_fill;
   sf::Color pressing_outline;
   sf::Color pressed_fill;
   sf::Color pressed_outline;
   sf::Color hover_pressed_fill;
   sf::Color hover_pressed_outline;
};

inline constexpr Palette STANDARD_PALETTE{
   .fill = {38, 42, 66},
   .outline = {78, 86, 130},
   .hover_fill = {54, 62, 102},
   .hover_outline = {108, 135, 190},
   .pressing_fill = {82, 66, 128},
   .pressing_outline = {128, 108, 180},
   .pressed_fill = {64, 54, 112},
   .pressed_outline = {108, 92, 160},
   .hover_pressed_fill = {82, 70, 140},
   .hover_pressed_outline = {140, 120, 200},
};

inline constexpr Palette PRIMARY_PALETTE{
   .fill = {72, 98, 214},
   .outline = {124, 152, 255},
   .hover_fill = {88, 116, 238},
   .hover_outline = {154, 176, 255},
   .pressing_fill = {58, 80, 182},
   .pressing_outline = {104, 130, 230},
   .pressed_fill = {66, 90, 202},
   .pressed_outline = {116, 142, 244},
   .hover_pressed_fill = {88, 116, 238},
   .hover_pressed_outline = {154, 176, 255},
};

} // namespace theme
