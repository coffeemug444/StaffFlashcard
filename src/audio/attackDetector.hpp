#pragma once

#include <array>
#include <cstdint>
#include <span>

// Notices when a string is struck: the level then rises, while a ringing note
// only fades. Feed it consecutive short blocks of audio.
class AttackDetector
{
public:
   // Returns whether the block is clearly louder than the ones before it.
   bool update(std::span<const std::int16_t> block);

   // Forgets the earlier blocks.
   void reset();

private:
   // The levels of the latest blocks. An attack may be spread over two.
   std::array<double, 3> m_levels{};
   bool m_primed{false};
};
