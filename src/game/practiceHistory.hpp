#pragma once

#include <iosfwd>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

// Remembers how quickly the player answers each note or chord, and the best
// sprint scores. Items are identified by name, such as "Bb2" or "G major".
class PracticeHistory
{
public:
   // Slower answers are recorded as this, and so are skipped items.
   static constexpr float MISS_SECONDS = 12.f;

   void recordAnswer(const std::string& item, float seconds);
   std::optional<float> averageSeconds(const std::string& item) const;

   // How often to choose each item relative to the others: slow items up to 3
   // times as often as typical ones, quick ones down to half as often.
   std::vector<double> weights(std::span<const std::string> items) const;

   std::optional<int> bestScore(const std::string& exercise) const;
   // Returns whether this is a new best.
   bool recordScore(const std::string& exercise, int score);

   // Invalid lines are ignored.
   void read(std::istream& in);
   void write(std::ostream& out) const;

private:
   struct Times
   {
      float average_seconds{0.f}; // recent answers count more
      int answers{0};
   };

   std::map<std::string, Times> m_times;
   std::map<std::string, int> m_best_scores;
};
