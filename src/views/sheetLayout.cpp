#include "sheetLayout.hpp"

#include <algorithm>
#include <utility>

namespace sheet
{

namespace
{

// In the coordinates of the big staff.
constexpr float NOTES_GAP = 90.f; // after the key signature
constexpr float NARROWEST_STEP = 100.f;
constexpr float WIDEST_STEP = 190.f;

constexpr float STEM_LENGTH = 3.3f * LINE_SPACE;
constexpr float SHORTEST_STEM = 2.4f * LINE_SPACE;
constexpr float STEEPEST_BEAM = 1.2f * LINE_SPACE; // from end to end
constexpr int MIDDLE_LINE = (notation::BOTTOM_LINE + notation::TOP_LINE) / 2;

// Gives the groups of one beam one direction, and ends their stems on a
// straight line from the first to the last that is not steep and leaves
// every stem long enough.
void endStemsOnBeam(std::vector<WrittenGroup>& groups, const std::vector<std::size_t>& beam)
{
   const bool up = groups.at(beam.front()).up;
   const auto natural = [&](std::size_t index) {
      const WrittenGroup& group = groups.at(index);
      return up ? group.high_y - STEM_LENGTH : group.low_y + STEM_LENGTH;
   };
   for (const std::size_t index : beam)
   {
      groups.at(index).up = up;
   }
   const float left = groups.at(beam.front()).stemX();
   const float width = std::max(groups.at(beam.back()).stemX() - left, 1.f);
   float start = natural(beam.front());
   const float rise = std::clamp(natural(beam.back()) - start, -STEEPEST_BEAM, STEEPEST_BEAM);
   const auto beam_y = [&](std::size_t index) {
      return start + (rise * (groups.at(index).stemX() - left) / width);
   };
   float shift = 0.f;
   for (const std::size_t index : beam)
   {
      const WrittenGroup& group = groups.at(index);
      const float limit = up ? group.high_y - SHORTEST_STEM : group.low_y + SHORTEST_STEM;
      shift = up ? std::min(shift, limit - beam_y(index)) : std::max(shift, limit - beam_y(index));
   }
   start += shift;
   for (const std::size_t index : beam)
   {
      groups.at(index).tip_y = beam_y(index);
      groups.at(index).beam = beam;
   }
}

} // namespace

std::vector<Line> breakIntoLines(const Piece& piece)
{
   const float notes_left = KEY_X + 50.f
      + (static_cast<float>(piece.key_signature.positions.size())
         * notation::KEY_SIGNATURE_SPACING)
      + NOTES_GAP;
   const float room = (WIDTH / SCALE) - notes_left;
   const std::size_t most = static_cast<std::size_t>(room / NARROWEST_STEP);

   std::vector<Line> lines;
   const auto add = [&](std::size_t first, std::size_t count, bool new_bar) {
      const bool fits = not lines.empty() and lines.back().count + count <= most;
      if (not fits)
      {
         lines.push_back(
            {.first = first, .count = 0, .bars = {}, .notes_left = notes_left, .spacing = 0.f});
      }
      else if (new_bar)
      {
         lines.back().bars.push_back(first);
      }
      lines.back().count += count;
   };
   std::vector<std::size_t> bars = piece.bar_starts;
   if (bars.empty() or bars.front() != 0)
   {
      bars.insert(bars.begin(), 0);
   }
   for (std::size_t bar = 0; bar < bars.size(); ++bar)
   {
      const std::size_t end = bar + 1 < bars.size() ? bars.at(bar + 1) : piece.steps.size();
      // A bar that is too long for one line goes over several.
      for (std::size_t first = bars.at(bar); first < end; first += most)
      {
         add(first, std::min(most, end - first), first == bars.at(bar));
      }
   }
   for (Line& line : lines)
   {
      line.spacing = std::min(room / static_cast<float>(line.count), WIDEST_STEP);
   }
   return lines;
}

void addWrittenGroups(
   std::vector<WrittenGroup>& groups,
   const Piece& piece,
   std::size_t step,
   float x,
   const StaffY& y_of)
{
   const std::vector<NoteOctave>& notes = piece.steps.at(step);
   const std::vector<NoteValue>& values = piece.values.at(step);
   const std::size_t first = groups.size();
   for (std::size_t i = 0; i < notes.size(); ++i)
   {
      const NoteValue& value = values.at(i);
      const int position = mapNoteToStaffIndex(notes.at(i));
      const auto same = std::ranges::find_if(
         groups.begin() + static_cast<std::ptrdiff_t>(first),
         groups.end(),
         [&](const WrittenGroup& group) {
            return group.value.voice == value.voice and group.value.halvings == value.halvings;
         });
      if (same != groups.end())
      {
         same->positions.push_back(position);
         same->high_y = y_of(position);
         continue;
      }
      groups.push_back({
         .step = step,
         .x = x,
         .positions = {position},
         .low_y = y_of(position),
         .high_y = y_of(position),
         .value = value,
         .up = true,
         .tip_y = 0.f,
         .beam = {},
      });
   }
   // Stems as the file says. Otherwise two voices point apart, and one
   // points away from the edge of the staff.
   const std::size_t count = groups.size() - first;
   for (std::size_t i = first; i < groups.size(); ++i)
   {
      WrittenGroup& group = groups.at(i);
      const float middle =
         static_cast<float>(group.positions.front() + group.positions.back()) / 2.f;
      group.up = group.value.stem_up.value_or(
         count > 1 ? i + 1 == groups.size() : middle < static_cast<float>(MIDDLE_LINE));
      group.tip_y = group.up ? group.high_y - STEM_LENGTH : group.low_y + STEM_LENGTH;
   }
}

void joinBeams(std::vector<WrittenGroup>& groups, std::span<const std::size_t> bars)
{
   // The beams that have begun and not ended, by voice.
   using OpenBeam = std::pair<int, std::vector<std::size_t>>;
   std::vector<OpenBeam> open;
   for (std::size_t i = 0; i < groups.size(); ++i)
   {
      if (std::ranges::contains(bars, groups.at(i).step)
          and (i == 0 or groups.at(i - 1).step != groups.at(i).step))
      {
         open.clear();
      }
      const NoteValue& value = groups.at(i).value;
      auto run = std::ranges::find(open, value.voice, &OpenBeam::first);
      if (value.halvings < EIGHTH or value.beam == NoteValue::Beam::NONE)
      {
         continue;
      }
      if (value.beam == NoteValue::Beam::BEGIN)
      {
         if (run != open.end())
         {
            open.erase(run);
         }
         open.push_back({value.voice, {i}});
         continue;
      }
      if (run == open.end())
      {
         continue;
      }
      run->second.push_back(i);
      if (value.beam != NoteValue::Beam::END)
      {
         continue;
      }
      const std::vector<std::size_t> beam = std::move(run->second);
      open.erase(run);
      endStemsOnBeam(groups, beam);
   }
}

} // namespace sheet
