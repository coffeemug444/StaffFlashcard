#include "noteLayout.hpp"

#include <algorithm>
#include <cstdlib>
#include <functional>

namespace
{

// Accidentals are about five staff positions tall. Closer ones go side by side.
constexpr int ACCIDENTAL_CLEARANCE = 6;

} // namespace

std::vector<bool> headsMovedAside(std::span<const NoteOctave> notes)
{
   std::vector<std::size_t> order(notes.size());
   for (std::size_t i = 0; i < order.size(); ++i)
   {
      order.at(i) = i;
   }
   const auto position = [&](std::size_t i) { return mapNoteToStaffIndex(notes[i]); };
   std::ranges::sort(order, {}, position);

   std::vector<bool> aside(notes.size(), false);
   for (std::size_t i = 1; i < order.size(); ++i)
   {
      const std::size_t previous = order.at(i - 1);
      const std::size_t current = order.at(i);
      if (position(current) - position(previous) <= 1 and not aside.at(previous))
      {
         aside.at(current) = true;
      }
   }
   return aside;
}

std::vector<int> accidentalColumns(std::span<const SpelledNote> notes)
{
   const auto position = [&](std::size_t i) { return mapNoteToStaffIndex(notes[i].note); };
   std::vector<std::size_t> order;
   for (std::size_t i = 0; i < notes.size(); ++i)
   {
      if (notes[i].accidental.has_value())
      {
         order.push_back(i);
      }
   }
   std::ranges::sort(order, std::ranges::greater{}, position);

   std::vector<int> columns(notes.size(), 0);
   std::vector<std::size_t> placed;
   for (const std::size_t note : order)
   {
      const auto collides = [&](std::size_t other) {
         return columns.at(other) == columns.at(note)
            and std::abs(position(other) - position(note)) < ACCIDENTAL_CLEARANCE;
      };
      while (std::ranges::any_of(placed, collides))
      {
         ++columns.at(note);
      }
      placed.push_back(note);
   }
   return columns;
}
