#include "theme.hpp"

namespace theme
{

namespace
{

// Muted indigo with warm gold notes.
constexpr sf::Color NIGHT_TEXT{236, 239, 252};
constexpr Theme NIGHT{
   .background = {14, 12, 28},
   .panel_fill = {21, 20, 43},
   .panel_outline = {48, 51, 92},
   .text_primary = NIGHT_TEXT,
   .text_secondary = {164, 173, 212},
   .text_muted = {128, 136, 176},
   .text_error = {255, 150, 140},
   .text_title = {255, 215, 90},
   .staff = {92, 104, 168},
   .clef = {126, 146, 226},
   .ledger = {92, 104, 168},
   .note = {255, 215, 90},
   .glow = {165, 255, 160},
   .hot_glow = {255, 120, 50},
   .ghost = {160, 195, 255},
   .board = {40, 31, 42},
   .fret = {104, 96, 124},
   .string = {152, 154, 184},
   .inlay = {78, 68, 88},
   .marker = {255, 215, 90},
   .heat_fast = {92, 58, 52},
   .heat_slow = {255, 160, 110},
   .disabled = {{24, 25, 44}, {38, 41, 66}, {88, 94, 126}},
   .standard = {
      .normal = {{36, 39, 66}, {62, 68, 112}, NIGHT_TEXT},
      .hovered = {{50, 56, 94}, {98, 118, 176}, NIGHT_TEXT},
      .pressing = {{82, 66, 128}, {128, 108, 180}, NIGHT_TEXT},
      .checked = {{86, 72, 156}, {142, 124, 220}, NIGHT_TEXT},
      .checked_hovered = {{100, 86, 176}, {164, 146, 240}, NIGHT_TEXT},
   },
   .primary = {
      .normal = {{255, 215, 90}, {255, 228, 140}, {44, 34, 8}},
      .hovered = {{255, 226, 128}, {255, 240, 180}, {44, 34, 8}},
      .pressing = {{226, 186, 66}, {240, 204, 100}, {44, 34, 8}},
      .checked = {{255, 215, 90}, {255, 228, 140}, {44, 34, 8}},
      .checked_hovered = {{255, 226, 128}, {255, 240, 180}, {44, 34, 8}},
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
   .hot_glow = {220, 84, 16},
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
