#pragma once

#include <SFML/Graphics/View.hpp>
#include <SFML/System/Vector2.hpp>

#include <algorithm>

namespace ui
{

// Every screen is laid out on a canvas of this size, whatever the window size.
inline constexpr sf::Vector2f CANVAS_SIZE{960.f, 640.f};
inline constexpr float CANVAS_MARGIN = 40.f;

// Shows the whole canvas as large as possible, centered in the target.
inline sf::View canvasView(sf::Vector2u target_size)
{
   const sf::Vector2f target{target_size};
   const float scale = std::min(target.x / CANVAS_SIZE.x, target.y / CANVAS_SIZE.y);
   const sf::Vector2f size{
      CANVAS_SIZE.x * scale / target.x,
      CANVAS_SIZE.y * scale / target.y,
   };
   sf::View view{sf::FloatRect{{0.f, 0.f}, CANVAS_SIZE}};
   view.setViewport({{(1.f - size.x) / 2.f, (1.f - size.y) / 2.f}, size});
   return view;
}

} // namespace ui
