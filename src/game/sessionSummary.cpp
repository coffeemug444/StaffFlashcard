#include "sessionSummary.hpp"

#include <algorithm>
#include <functional>
#include <map>
#include <utility>

namespace
{

struct Mean
{
   float total{0.f};
   int count{0};

   void add(float value)
   {
      total += value;
      ++count;
   }
   float value() const { return count > 0 ? total / static_cast<float>(count) : 0.f; }
};

} // namespace

SessionSummary summarise(std::span<const Answer> answers)
{
   Mean overall;
   int skipped = 0;
   std::map<std::string, Mean> items;
   std::map<std::pair<int, int>, Mean> places;
   for (const Answer& answer : answers)
   {
      if (answer.skipped)
      {
         ++skipped;
      }
      else
      {
         overall.add(answer.seconds);
      }
      items[answer.item].add(answer.seconds);
      for (const FretPlace& place : answer.places)
      {
         places[{place.string, place.fret}].add(answer.seconds);
      }
   }

   SessionSummary summary{
      .answers = overall.count,
      .skipped = skipped,
      .average_seconds = overall.value(),
      .items = {},
      .places = {},
   };
   for (const auto& [name, mean] : items)
   {
      summary.items.push_back({.name = name, .seconds = mean.value()});
   }
   std::ranges::stable_sort(
      summary.items, std::ranges::greater{}, &SessionSummary::Item::seconds);
   for (const auto& [place, mean] : places)
   {
      summary.places.push_back({
         .place = {.string = place.first, .fret = place.second},
         .seconds = mean.value(),
      });
   }
   return summary;
}
