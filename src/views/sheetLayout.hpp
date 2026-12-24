#pragma once

#include "music/piece.hpp"
#include "ui/canvas.hpp"
#include "views/staffNotation.hpp"

#include <cstddef>
#include <functional>
#include <span>
#include <vector>

// How a piece is set out as a sheet: which steps go on which line, and which
// of its notes share a stem or a beam. Drawing it is SheetView's.
namespace sheet
{

// A sheet is made of lines of a staff that is this much smaller than the big
// one of the drills.
inline constexpr float SCALE = 0.3f;
inline constexpr float LEFT = 40.f;
inline constexpr float WIDTH = ui::CANVAS_SIZE.x - (2.f * LEFT);
// In the coordinates of the big staff: where the key signature of a line is.
inline constexpr float KEY_X = 110.f;

// Notes as they are written are drawn at the size of the sheet. Their lengths
// are in line spaces of its staff.
inline constexpr float LINE_SPACE = 2.f * notation::STAFF_STEP * SCALE;
inline constexpr float HEAD_HALF_WIDTH = 0.6f * LINE_SPACE;
inline constexpr float STEM_WIDTH = 1.3f;
inline constexpr int EIGHTH = 3; // halvings: from here on notes have flags or beams

// One line of the sheet.
struct Line
{
   std::size_t first; // step
   std::size_t count;
   std::vector<std::size_t> bars; // the steps that begin a bar within the line
   float notes_left; // where the notes begin, in the big staff
   float spacing; // from one step to the next
};

// Breaks the piece into lines, between bars where it can.
std::vector<Line> breakIntoLines(const Piece& piece);

// The notes of a step that share a stem: one voice and one value.
struct WrittenGroup
{
   std::size_t step;
   float x;
   std::vector<int> positions; // on the staff, lowest first
   float low_y; // of the lowest and the highest head
   float high_y;
   NoteValue value;
   bool up; // the stem
   float tip_y; // where the stem ends
   // The groups it shares a beam with, itself included, in order; empty if
   // it has flags of its own.
   std::vector<std::size_t> beam;

   float stemX() const
   {
      return x + ((up ? 1.f : -1.f) * (HEAD_HALF_WIDTH - (STEM_WIDTH / 2.f)));
   }
};

// Where a staff position is on the canvas, for the line that is set out.
using StaffY = std::function<float(int)>;

// Adds the groups of a step, which is drawn at x.
void addWrittenGroups(
   std::vector<WrittenGroup>& groups,
   const Piece& piece,
   std::size_t step,
   float x,
   const StaffY& y_of);

// Finds the groups of a line that are beamed together, and ends their stems
// on the beam. A beam that does not begin and end within the line is left
// out: its notes keep their flags. Neither does a beam cross a bar line:
// scanned scores have beams that never end.
void joinBeams(std::vector<WrittenGroup>& groups, std::span<const std::size_t> bars);

} // namespace sheet
