#include "attackDetector.hpp"

#include <algorithm>
#include <cmath>

namespace
{

// Of full scale. Quieter blocks are noise.
constexpr double MIN_LEVEL = 0.01;
// A ringing note wavers a little, for instance when two strings beat.
constexpr double RISE = 1.6;
constexpr double FULL_SCALE = 32768.0;

double levelOf(std::span<const std::int16_t> block)
{
   if (block.empty())
   {
      return 0.0;
   }
   double sum = 0.0;
   for (const std::int16_t sample : block)
   {
      const double value = static_cast<double>(sample) / FULL_SCALE;
      sum += value * value;
   }
   return std::sqrt(sum / static_cast<double>(block.size()));
}

} // namespace

bool AttackDetector::update(std::span<const std::int16_t> block)
{
   const double level = levelOf(block);
   const double quietest = std::ranges::min(m_levels);
   const bool attack = m_primed and level >= MIN_LEVEL and level > RISE * quietest;
   if (attack or not m_primed)
   {
      // The rest of the same rise is not another attack.
      m_levels.fill(level);
      m_primed = true;
   }
   else
   {
      std::ranges::rotate(m_levels, m_levels.begin() + 1);
      m_levels.back() = level;
   }
   return attack;
}

void AttackDetector::reset()
{
   m_levels.fill(0.0);
   m_primed = false;
}
