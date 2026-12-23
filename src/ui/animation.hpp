#pragma once

#include <SFML/Graphics/Color.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>

namespace ui
{

using TimePoint = std::chrono::steady_clock::time_point;

// How much of an animation has passed, from 0 to 1.
inline float progressSince(TimePoint start, float duration_seconds, TimePoint now)
{
   const std::chrono::duration<float> elapsed = now - start;
   return std::clamp(elapsed.count() / duration_seconds, 0.f, 1.f);
}

// Starts fast and slows down.
inline float easeOut(float progress)
{
   const float remaining = 1.f - progress;
   return 1.f - (remaining * remaining * remaining);
}

// Moves a value towards a goal at a speed that does not depend on the frame
// rate. After the time constant, about a third of the distance is left.
inline float approach(float value, float goal, float time_constant, float elapsed_seconds)
{
   return goal + ((value - goal) * std::exp(-elapsed_seconds / time_constant));
}

inline sf::Color mixColors(sf::Color from, sf::Color to, float amount)
{
   const auto mix = [&](std::uint8_t a, std::uint8_t b) {
      return static_cast<std::uint8_t>(
         std::lround(std::lerp(static_cast<float>(a), static_cast<float>(b), amount)));
   };
   return {mix(from.r, to.r), mix(from.g, to.g), mix(from.b, to.b), mix(from.a, to.a)};
}

inline sf::Color faded(sf::Color color, float opacity)
{
   color.a = static_cast<std::uint8_t>(std::lround(static_cast<float>(color.a) * opacity));
   return color;
}

} // namespace ui
