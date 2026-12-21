#pragma once

#include <SFML/Graphics/Color.hpp>

namespace theme
{

// Muted slate/indigo palette with restrained violet accents.
inline constexpr sf::Color STANDARD_FILL{38, 42, 66};
inline constexpr sf::Color STANDARD_OUTLINE{78, 86, 130};
inline constexpr sf::Color HOVER_FILL{54, 62, 102};
inline constexpr sf::Color HOVER_OUTLINE{108, 135, 190};
inline constexpr sf::Color PRESSING_FILL{82, 66, 128};
inline constexpr sf::Color PRESSING_OUTLINE{128, 108, 180};
inline constexpr sf::Color PRESSED_FILL{64, 54, 112};
inline constexpr sf::Color PRESSED_OUTLINE{108, 92, 160};
inline constexpr sf::Color HOVER_PRESSED_FILL{82, 70, 140};
inline constexpr sf::Color HOVER_PRESSED_OUTLINE{140, 120, 200};

} // namespace theme
