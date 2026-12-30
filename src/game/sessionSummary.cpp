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
   std::map<std::string, Mean> items;
   std::map<std::string, int> item_mistakes;
   std::map<std::string, const Answer*> slowest;
   int mistakes = 0;
   std::map<std::pair<int, int>, Mean> places;
   for (const Answer& answer : answers)
   {
      overall.add(answer.seconds);
      items[answer.item].add(answer.seconds);
      const Answer*& slowest_answer = slowest[answer.item];
      if (slowest_answer == nullptr or answer.seconds > slowest_answer->seconds)
      {
         slowest_answer = &answer;
      }
      if (answer.mistake)
      {
         ++item_mistakes[answer.item];
         ++mistakes;
      }
      for (const FretPlace& place : answer.places)
      {
         places[{place.string, place.fret}].add(answer.seconds);
      }
   }

   SessionSummary summary{
      .answers = overall.count,
      .average_seconds = overall.value(),
      .mistakes = mistakes,
      .items = {},
      .places = {},
   };
   for (const auto& [name, mean] : items)
   {
      summary.items.push_back({
         .name = name,
         .seconds = mean.value(),
         .mistakes = item_mistakes[name],
         .places = slowest.at(name)->places,
         .notes = slowest.at(name)->notes,
      });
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
