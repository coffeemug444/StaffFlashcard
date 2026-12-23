#include "practiceHistory.hpp"

#include <algorithm>
#include <cmath>
#include <istream>
#include <iterator>
#include <ostream>
#include <sstream>

namespace
{

// The first answers are averaged evenly; later the latest has this weight.
constexpr float LATEST_ANSWER_WEIGHT = 0.3f;

constexpr double MIN_WEIGHT = 0.5;
constexpr double MAX_WEIGHT = 3.0;
constexpr double UNSEEN_WEIGHT = 1.5;
constexpr float MIN_TYPICAL_SECONDS = 0.1f;

float median(std::vector<float> values)
{
   const auto middle = std::next(values.begin(), std::ssize(values) / 2);
   std::ranges::nth_element(values, middle);
   return *middle;
}

} // namespace

void PracticeHistory::recordAnswer(const std::string& item, float seconds)
{
   Times& times = m_times[item];
   ++times.answers;
   const float weight =
      std::max(LATEST_ANSWER_WEIGHT, 1.f / static_cast<float>(times.answers));
   times.average_seconds +=
      weight * (std::clamp(seconds, 0.f, MISS_SECONDS) - times.average_seconds);
}

std::optional<float> PracticeHistory::averageSeconds(const std::string& item) const
{
   const auto it = m_times.find(item);
   return it != m_times.end() ? std::optional{it->second.average_seconds} : std::nullopt;
}

std::vector<double> PracticeHistory::weights(std::span<const std::string> items) const
{
   std::vector<float> known;
   for (const std::string& item : items)
   {
      if (const std::optional<float> seconds = averageSeconds(item))
      {
         known.push_back(*seconds);
      }
   }
   if (known.empty())
   {
      return std::vector<double>(items.size(), 1.0);
   }

   const float typical = std::max(median(std::move(known)), MIN_TYPICAL_SECONDS);
   std::vector<double> out;
   out.reserve(items.size());
   for (const std::string& item : items)
   {
      const std::optional<float> seconds = averageSeconds(item);
      out.push_back(
         seconds.has_value()
            ? std::clamp<double>(*seconds / typical, MIN_WEIGHT, MAX_WEIGHT)
            : UNSEEN_WEIGHT);
   }
   return out;
}

// Each line is "time <average seconds> <answers> <item>"; items may contain
// spaces.

void PracticeHistory::read(std::istream& in)
{
   std::string text;
   while (std::getline(in, text))
   {
      std::istringstream line{text};
      std::string kind;
      std::string item;
      Times times;
      line >> kind >> times.average_seconds >> times.answers >> std::ws;
      if (std::getline(line, item) and kind == "time" and times.average_seconds >= 0.f
          and times.average_seconds <= MISS_SECONDS and times.answers > 0)
      {
         m_times.insert_or_assign(item, times);
      }
   }
}

void PracticeHistory::write(std::ostream& out) const
{
   for (const auto& [item, times] : m_times)
   {
      out << "time " << times.average_seconds << ' ' << times.answers << ' ' << item << '\n';
   }
}
