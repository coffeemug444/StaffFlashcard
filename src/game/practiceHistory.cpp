#include "practiceHistory.hpp"

#include <algorithm>
#include <cmath>
#include <istream>
#include <iterator>
#include <ostream>
#include <sstream>
#include <utility>

namespace
{

// The first answers are averaged evenly; later the latest has this weight.
constexpr float LATEST_ANSWER_WEIGHT = 0.3f;

constexpr double MIN_WEIGHT = 0.5;
constexpr double MAX_WEIGHT = 3.0;
constexpr double UNSEEN_WEIGHT = 1.5;
constexpr float MIN_TYPICAL_SECONDS = 0.1f;

constexpr std::string_view PLACE_SEPARATOR = " @";
constexpr std::size_t DATE_LENGTH = 10;

// Slow and unreliable items both need more practice.
float difficulty(const PracticeHistory::Times& times)
{
   return times.average_seconds * (1.f + times.mistake_rate);
}

float median(std::vector<float> values)
{
   const auto middle = std::next(values.begin(), std::ssize(values) / 2);
   std::ranges::nth_element(values, middle);
   return *middle;
}

} // namespace

std::string noteItem(NoteOctave note, std::span<const FretPlace> places)
{
   std::string item = pitchName(note);
   if (places.size() == 1)
   {
      item += PLACE_SEPARATOR;
      item += STRING_NAMES.at(places.front().string);
   }
   return item;
}

std::string itemLabel(std::string_view item)
{
   const std::size_t separator = item.find(PLACE_SEPARATOR);
   if (separator == std::string_view::npos)
   {
      return std::string{item};
   }
   return std::string{item.substr(0, separator)} + " on "
      + std::string{item.substr(separator + PLACE_SEPARATOR.size())};
}

std::vector<FretPlace> placesOfItem(std::string_view item)
{
   const std::size_t separator = item.find(PLACE_SEPARATOR);
   const std::optional<NoteOctave> note = parsePitchName(item.substr(0, separator));
   if (not note.has_value())
   {
      return {};
   }
   std::vector<FretPlace> places = placesOfNote(*note);
   if (separator != std::string_view::npos)
   {
      const std::string_view string = item.substr(separator + PLACE_SEPARATOR.size());
      std::erase_if(places, [&](FretPlace place) {
         return STRING_NAMES.at(place.string) != string;
      });
   }
   return places;
}

void PracticeHistory::recordAnswer(const std::string& item, float seconds, bool mistake)
{
   Times& times = m_times[item];
   ++times.answers;
   const float weight =
      std::max(LATEST_ANSWER_WEIGHT, 1.f / static_cast<float>(times.answers));
   times.average_seconds +=
      weight * (std::clamp(seconds, 0.f, MAX_SECONDS) - times.average_seconds);
   times.mistake_rate += weight * ((mistake ? 1.f : 0.f) - times.mistake_rate);
}

const PracticeHistory::Times* PracticeHistory::find(const std::string& item) const
{
   auto it = m_times.find(item);
   if (it == m_times.end())
   {
      const std::size_t separator = item.find(PLACE_SEPARATOR);
      if (separator != std::string::npos)
      {
         it = m_times.find(item.substr(0, separator));
      }
   }
   return it != m_times.end() ? &it->second : nullptr;
}

std::optional<float> PracticeHistory::averageSeconds(const std::string& item) const
{
   const Times* times = find(item);
   return times != nullptr ? std::optional{times->average_seconds} : std::nullopt;
}

std::optional<float> PracticeHistory::mistakeRate(const std::string& item) const
{
   const Times* times = find(item);
   return times != nullptr ? std::optional{times->mistake_rate} : std::nullopt;
}

std::vector<double> PracticeHistory::weights(std::span<const std::string> items) const
{
   std::vector<float> known;
   for (const std::string& item : items)
   {
      if (const Times* times = find(item))
      {
         known.push_back(difficulty(*times));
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
      const Times* times = find(item);
      out.push_back(
         times != nullptr
            ? std::clamp<double>(difficulty(*times) / typical, MIN_WEIGHT, MAX_WEIGHT)
            : UNSEEN_WEIGHT);
   }
   return out;
}

std::optional<int> PracticeHistory::bestScore(const std::string& exercise) const
{
   const auto it = m_best_scores.find(exercise);
   return it != m_best_scores.end() ? std::optional{it->second} : std::nullopt;
}

bool PracticeHistory::recordScore(const std::string& exercise, int score)
{
   if (score <= bestScore(exercise).value_or(0))
   {
      return false;
   }
   m_best_scores.insert_or_assign(exercise, score);
   return true;
}

void PracticeHistory::recordSession(Session session)
{
   m_sessions.push_back(std::move(session));
}

// Each line is one of these; the names at the end may contain spaces.
//    item <average seconds> <answers> <mistake rate> <item>
//    time <average seconds> <answers> <item>     (written by older versions)
//    best <score> <exercise>
//    session <date> <answers> <average seconds> <mistakes> <exercise>

void PracticeHistory::read(std::istream& in)
{
   std::string text;
   while (std::getline(in, text))
   {
      std::istringstream line{text};
      std::string kind;
      std::string name;
      line >> kind;
      if (kind == "time" or kind == "item")
      {
         Times times;
         line >> times.average_seconds >> times.answers;
         if (kind == "item")
         {
            line >> times.mistake_rate;
         }
         line >> std::ws;
         if (std::getline(line, name) and times.average_seconds >= 0.f
             and times.average_seconds <= MAX_SECONDS and times.answers > 0
             and times.mistake_rate >= 0.f and times.mistake_rate <= 1.f)
         {
            m_times.insert_or_assign(name, times);
         }
      }
      else if (kind == "best")
      {
         int score = 0;
         line >> score >> std::ws;
         if (std::getline(line, name) and score > 0)
         {
            m_best_scores.insert_or_assign(name, score);
         }
      }
      else if (kind == "session")
      {
         Session session;
         line >> session.date >> session.answers >> session.average_seconds
            >> session.mistakes >> std::ws;
         if (std::getline(line, session.exercise) and session.date.size() == DATE_LENGTH
             and session.answers > 0 and session.average_seconds >= 0.f
             and session.mistakes >= 0)
         {
            m_sessions.push_back(std::move(session));
         }
      }
   }
}

void PracticeHistory::write(std::ostream& out) const
{
   for (const auto& [item, times] : m_times)
   {
      out << "item " << times.average_seconds << ' ' << times.answers << ' '
          << times.mistake_rate << ' ' << item << '\n';
   }
   for (const auto& [exercise, score] : m_best_scores)
   {
      out << "best " << score << ' ' << exercise << '\n';
   }
   for (const Session& session : m_sessions)
   {
      out << "session " << session.date << ' ' << session.answers << ' '
          << session.average_seconds << ' ' << session.mistakes << ' ' << session.exercise
          << '\n';
   }
}
