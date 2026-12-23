#include "theme.hpp"

namespace theme
{

namespace
{

// The paper theme by lamplight: cream ink on dark walnut, with the same
// walnut and green accents.
constexpr sf::Color NIGHT_CREAM{240, 230, 212};
constexpr sf::Color NIGHT_ON_GREEN{250, 246, 236};
constexpr Theme NIGHT{
   .background = {30, 24, 20},
   .panel_fill = {38, 31, 26},
   .panel_outline = {70, 58, 47},
   .text_primary = NIGHT_CREAM,
   .text_secondary = {196, 180, 156},
   .text_muted = {150, 134, 114},
   .text_error = {236, 120, 100},
   .text_title = {218, 164, 116},
   .staff = {140, 122, 102},
   .clef = {226, 212, 190},
   .ledger = {140, 122, 102},
   .note = {246, 238, 222},
   .glow = {110, 196, 128},
   .ghost = {224, 116, 88},
   .board = {84, 62, 43},
   .fret = {142, 116, 86},
   .string = {178, 158, 130},
   .inlay = {116, 90, 64},
   .marker = {244, 176, 112},
   .heat_fast = {112, 84, 60},
   .heat_slow = {255, 150, 96},
   .disabled = {{34, 28, 23}, {50, 41, 34}, {112, 98, 82}},
   .standard = {
      .normal = {{54, 44, 36}, {88, 72, 58}, NIGHT_CREAM},
      .hovered = {{68, 55, 45}, {128, 104, 80}, NIGHT_CREAM},
      .pressing = {{128, 88, 56}, {160, 114, 76}, NIGHT_CREAM},
      .checked = {{150, 98, 58}, {196, 140, 92}, NIGHT_CREAM},
      .checked_hovered = {{166, 112, 70}, {212, 156, 106}, NIGHT_CREAM},
   },
   .primary = {
      .normal = {{58, 130, 86}, {84, 158, 110}, NIGHT_ON_GREEN},
      .hovered = {{70, 146, 98}, {100, 174, 124}, NIGHT_ON_GREEN},
      .pressing = {{46, 110, 72}, {66, 134, 92}, NIGHT_ON_GREEN},
      .checked = {{58, 130, 86}, {84, 158, 110}, NIGHT_ON_GREEN},
      .checked_hovered = {{70, 146, 98}, {100, 174, 124}, NIGHT_ON_GREEN},
   },
   .danger = {
      .normal = {{172, 62, 48}, {204, 96, 80}, NIGHT_CREAM},
      .hovered = {{190, 74, 58}, {220, 112, 94}, NIGHT_CREAM},
      .pressing = {{146, 50, 38}, {176, 78, 64}, NIGHT_CREAM},
      .checked = {{172, 62, 48}, {204, 96, 80}, NIGHT_CREAM},
      .checked_hovered = {{190, 74, 58}, {220, 112, 94}, NIGHT_CREAM},
   },
};

// Cream sheet music on a walnut stand.
constexpr sf::Color PAPER_INK{43, 35, 28};
constexpr sf::Color PAPER_CREAM{253, 247, 234};
constexpr Theme PAPER{
   .background = {243, 234, 216},
   .panel_fill = {250, 244, 231},
   .panel_outline = {218, 203, 176},
   .text_primary = PAPER_INK,
   .text_secondary = {92, 76, 60},
   .text_muted = {116, 98, 79},
   .text_error = {170, 44, 32},
   .text_title = {122, 70, 38},
   .staff = {128, 110, 92},
   .clef = {62, 50, 40},
   .ledger = {128, 110, 92},
   .note = {30, 25, 22},
   .glow = {58, 150, 76},
   .ghost = {176, 72, 48},
   .board = {211, 180, 137},
   .fret = {158, 126, 88},
   .string = {104, 82, 60},
   .inlay = {236, 217, 184},
   .marker = {128, 44, 24},
   .heat_fast = {246, 222, 200},
   .heat_slow = {128, 28, 12},
   .disabled = {{241, 233, 216}, {228, 217, 194}, {168, 153, 130}},
   .standard = {
      .normal = {{235, 223, 199}, {207, 188, 156}, PAPER_INK},
      .hovered = {{226, 209, 178}, {180, 150, 110}, PAPER_INK},
      .pressing = {{160, 116, 78}, {126, 86, 54}, PAPER_CREAM},
      .checked = {{138, 90, 54}, {108, 68, 40}, PAPER_CREAM},
      .checked_hovered = {{154, 104, 66}, {108, 68, 40}, PAPER_CREAM},
   },
   .primary = {
      .normal = {{46, 110, 72}, {34, 86, 56}, PAPER_CREAM},
      .hovered = {{56, 128, 84}, {34, 86, 56}, PAPER_CREAM},
      .pressing = {{36, 90, 58}, {28, 72, 46}, PAPER_CREAM},
      .checked = {{46, 110, 72}, {34, 86, 56}, PAPER_CREAM},
      .checked_hovered = {{56, 128, 84}, {34, 86, 56}, PAPER_CREAM},
   },
   .danger = {
      .normal = {{170, 44, 32}, {128, 30, 22}, PAPER_CREAM},
      .hovered = {{188, 56, 42}, {128, 30, 22}, PAPER_CREAM},
      .pressing = {{144, 34, 24}, {108, 24, 16}, PAPER_CREAM},
      .checked = {{170, 44, 32}, {128, 30, 22}, PAPER_CREAM},
      .checked_hovered = {{188, 56, 42}, {128, 30, 22}, PAPER_CREAM},
   },
};

const Theme* active = &NIGHT;

} // namespace

const Theme& current()
{
   return *active;
}

void set(ThemeName name)
{
   active = name == ThemeName::PAPER ? &PAPER : &NIGHT;
}

} // namespace theme
