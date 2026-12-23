#pragma once

#include <SFML/Graphics/RenderTarget.hpp>

#include <string_view>

namespace ui
{

inline constexpr float TOOLTIP_HEIGHT = 36.f;

// Draws a one-line explanation, moved left if it would leave the canvas.
void drawTooltip(sf::RenderTarget& target, sf::Vector2f position, std::string_view text);

} // namespace ui
