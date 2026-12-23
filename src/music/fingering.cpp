#include "fingering.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>
#include <optional>

namespace
{

// The hand position is the fret of the index finger. The other fingers reach
// the three frets above it, and a fourth with a stretch.
constexpr int LOWEST_POSITION = 1;
constexpr int POSITION_COUNT = HIGHEST_FRET;
constexpr int REACH = 3;
constexpr int STRETCH = 1;

constexpr double SHIFT_COST = 1.0; // per fret the hand moves
constexpr double HEIGHT_COST = 0.15; // per step, per fret above first position
constexpr double STRETCH_COST = 2.0;
constexpr double FRET_COST = 0.02; // per fret of a note: between equals, the lower place
constexpr double IMPOSSIBLE = std::numeric_limits<double>::infinity();

// One way to play a step.
struct Shape
{
   std::vector<FretPlace> places;
   int lowest_fret; // of the fretted notes; 0 if all strings are open
   int highest_fret;
   int fret_sum;
};

void addShapes(
   std::span<const NoteOctave> notes,
   std::vector<FretPlace>& chosen,
   std::vector<Shape>& out)
{
   if (chosen.size() == notes.size())
   {
      Shape shape{.places = chosen, .lowest_fret = 0, .highest_fret = 0, .fret_sum = 0};
      for (const FretPlace& place : chosen)
      {
         shape.fret_sum += place.fret;
         if (place.fret > 0)
         {
            shape.lowest_fret =
               shape.lowest_fret == 0 ? place.fret : std::min(shape.lowest_fret, place.fret);
            shape.highest_fret = std::max(shape.highest_fret, place.fret);
         }
      }
      if (shape.highest_fret - shape.lowest_fret <= REACH + STRETCH)
      {
         out.push_back(std::move(shape));
      }
      return;
   }
   for (const FretPlace& place : placesOfNote(notes[chosen.size()]))
   {
      if (not std::ranges::contains(chosen, place.string, &FretPlace::string))
      {
         chosen.push_back(place);
         addShapes(notes, chosen, out);
         chosen.pop_back();
      }
   }
}

// What it costs to play the shape with the hand in the position, if it can be.
double costIn(const Shape& shape, int position)
{
   if (shape.highest_fret == 0)
   {
      return 0.0; // open strings need no hand
   }
   if (shape.lowest_fret < position or shape.highest_fret > position + REACH + STRETCH)
   {
      return IMPOSSIBLE;
   }
   return (shape.highest_fret > position + REACH ? STRETCH_COST : 0.0)
      + (FRET_COST * shape.fret_sum);
}

struct Choice
{
   double cost{IMPOSSIBLE}; // of everything up to here
   int previous_position{0};
   const Shape* shape{nullptr};
};

using Row = std::array<Choice, POSITION_COUNT>;

} // namespace

std::vector<std::vector<FretPlace>> fingerSteps(
   std::span<const std::vector<NoteOctave>> steps)
{
   std::vector<std::vector<Shape>> shapes(steps.size());
   for (std::size_t i = 0; i < steps.size(); ++i)
   {
      std::vector<FretPlace> chosen;
      addShapes(steps[i], chosen, shapes.at(i));
   }

   // The cheapest way to reach every hand position at every step.
   std::vector<Row> rows(steps.size());
   Row before{};
   for (Choice& choice : before)
   {
      choice.cost = 0.0;
   }
   for (std::size_t i = 0; i < steps.size(); ++i)
   {
      Row& row = rows.at(i);
      for (int position = 0; position < POSITION_COUNT; ++position)
      {
         Choice& choice = row.at(position);
         for (int from = 0; from < POSITION_COUNT; ++from)
         {
            const double cost = before.at(from).cost + (SHIFT_COST * std::abs(position - from));
            if (cost < choice.cost)
            {
               choice.cost = cost;
               choice.previous_position = from;
            }
         }
         // A step that cannot be played at all costs nothing anywhere.
         double best = shapes.at(i).empty() ? 0.0 : IMPOSSIBLE;
         for (const Shape& shape : shapes.at(i))
         {
            const double cost = costIn(shape, position + LOWEST_POSITION);
            if (cost < best)
            {
               best = cost;
               choice.shape = &shape;
            }
         }
         choice.cost += best + (HEIGHT_COST * position);
      }
      before = row;
   }

   std::vector<std::vector<FretPlace>> out(steps.size());
   if (steps.empty())
   {
      return out;
   }
   auto position = static_cast<int>(
      std::ranges::min_element(rows.back(), {}, &Choice::cost) - rows.back().begin());
   for (std::size_t i = steps.size(); i-- > 0;)
   {
      const Choice& choice = rows.at(i).at(position);
      if (choice.shape != nullptr)
      {
         out.at(i) = choice.shape->places;
      }
      position = choice.previous_position;
   }
   return out;
}
