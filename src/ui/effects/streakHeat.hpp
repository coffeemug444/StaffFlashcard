#pragma once

#include "ui/animation.hpp"
#include "ui/theme.hpp"

#include <algorithm>

// Warms the glow up as the streak grows, and cools it down after a miss.
class StreakHeat
{
public:
   void update(int streak, float elapsed_seconds)
   {
      constexpr float HOTTEST_STREAK = 10.f;
      constexpr float CHANGE_SECONDS = 0.5f;
      const float goal = std::min(static_cast<float>(streak) / HOTTEST_STREAK, 1.f);
      m_heat = ui::approach(m_heat, goal, CHANGE_SECONDS, elapsed_seconds);
   }

   sf::Color glow() const
   {
      return ui::mixColors(theme::current().glow, theme::current().hot_glow, m_heat);
   }

private:
   float m_heat{0.f};
};
