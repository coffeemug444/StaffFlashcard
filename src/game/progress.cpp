#include "progress.hpp"

#include <algorithm>
#include <functional>
#include <map>
#include <utility>

namespace
{

constexpr std::string_view PLACE_MARK = " @";

struct WeightedMean
{
   float total{0.f};
   float weight{0.f};

   void add(float value, float value_weight)
   {
      total += value * value_weight;
      weight += value_weight;
   }
   float value() const { return weight > 0.f ? total / weight : 0.f; }
};

using PlaceKey = std::pair<int, int>; // string, fret

std::vector<SessionSummary::Place> placeTimes(const PracticeHistory& history)
{
   // Enharmonic spellings share a place, so several items may meet in one.
   std::map<PlaceKey, WeightedMean> own;
   std::map<PlaceKey, WeightedMean> by_pitch;
   for (const auto& [item, times] : history.items())
   {
      const bool has_place = item.find(PLACE_MARK) != std::string::npos;
      for (const FretPlace& place : placesOfItem(item))
      {
         (has_place ? own : by_pitch)[{place.string, place.fret}].add(
            times.average_seconds, static_cast<float>(times.answers));
      }
   }
   for (const auto& [place, mean] : own)
   {
      by_pitch.insert_or_assign(place, mean);
   }

   std::vector<SessionSummary::Place> out;
   for (const auto& [place, mean] : by_pitch)
   {
      out.push_back({
         .place = {.string = place.first, .fret = place.second},
         .seconds = mean.value(),
      });
   }
   return out;
}

} // namespace

Progress summariseProgress(const PracticeHistory& history)
{
   Progress progress{
      .sessions = static_cast<int>(history.sessions().size()),
      .answers = 0,
      .places = placeTimes(history),
      .days = {},
      .slowest = {},
   };

   struct DayTotals
   {
      int answers{0};
      float seconds{0.f};
      int mistakes{0};
   };
   std::map<std::string, DayTotals> days; // ISO dates sort by time
   for (const PracticeHistory::Session& session : history.sessions())
   {
      DayTotals& day = days[session.date];
      day.answers += session.answers;
      day.seconds += session.average_seconds * static_cast<float>(session.answers);
      day.mistakes += session.mistakes;
      progress.answers += session.answers;
   }
   for (const auto& [date, day] : days)
   {
      const float answers = static_cast<float>(day.answers);
      progress.days.push_back({
         .date = date,
         .answers = day.answers,
         .average_seconds = day.seconds / answers,
         .mistake_rate = std::min(static_cast<float>(day.mistakes) / answers, 1.f),
      });
   }

   for (const auto& [item, times] : history.items())
   {
      progress.slowest.push_back({.name = item, .seconds = times.average_seconds});
   }
   std::ranges::stable_sort(
      progress.slowest, std::ranges::greater{}, &Progress::Item::seconds);
   return progress;
}
