#pragma once

#include "music/fretboard.hpp"
#include "music/note.hpp"

#include <iosfwd>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// The name of a note in the history. Where the exercise allows only one place
// to play it, the string is part of the name ("B3 @G"), so that the same pitch
// is remembered separately for each place. Otherwise it is just "B3".
std::string noteItem(NoteOctave note, std::span<const FretPlace> places);
// The item as shown to the player: "B3 on G".
std::string itemLabel(std::string_view item);
// Where a note item is played: its one place, or everywhere the pitch can be
// played. Empty for chords.
std::vector<FretPlace> placesOfItem(std::string_view item);

// Remembers how quickly and how reliably the player answers each note or
// chord, the best sprint scores, and one line per finished session. Items are
// identified by name, such as "Bb2", "B3 @G" or "G major".
class PracticeHistory
{
public:
   // Slower answers are recorded as this.
   static constexpr float MAX_SECONDS = 12.f;

   struct Times
   {
      float average_seconds{0.f}; // recent answers count more
      int answers{0};
      float mistake_rate{0.f}; // 0 to 1; recent answers count more
   };

   struct Session
   {
      std::string date; // YYYY-MM-DD
      int answers{0};
      float average_seconds{0.f};
      int mistakes{0};
      std::string exercise;

      bool operator==(const Session&) const = default;
   };

   // A mistake is a wrong note that was played before the right one.
   void recordAnswer(const std::string& item, float seconds, bool mistake = false);
   // A note in one place that has not been answered yet falls back to what is
   // known about its pitch.
   std::optional<float> averageSeconds(const std::string& item) const;
   std::optional<float> mistakeRate(const std::string& item) const;

   // How often to choose each item relative to the others: slow or often
   // mistaken items up to 3 times as often as typical ones, quick ones down to
   // half as often.
   std::vector<double> weights(std::span<const std::string> items) const;

   std::optional<int> bestScore(const std::string& exercise) const;
   // Returns whether this is a new best.
   bool recordScore(const std::string& exercise, int score);

   void recordSession(Session session);

   const std::map<std::string, Times>& items() const { return m_times; }
   // Oldest first.
   const std::vector<Session>& sessions() const { return m_sessions; }

   // Invalid lines are ignored.
   void read(std::istream& in);
   void write(std::ostream& out) const;

private:
   const Times* find(const std::string& item) const;

   std::map<std::string, Times> m_times;
   std::map<std::string, int> m_best_scores;
   std::vector<Session> m_sessions;
};
