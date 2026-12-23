#pragma once

#include "game/settings.hpp"

#include <SFML/Graphics/Color.hpp>

namespace theme
{

struct ButtonColors
{
   sf::Color fill;
   sf::Color outline;
   sf::Color text;
};

// The looks of a button. "Checked" only applies to toggles.
struct ButtonPalette
{
   ButtonColors normal;
   ButtonColors hovered;
   ButtonColors pressing;
   ButtonColors checked;
   ButtonColors checked_hovered;
};

struct Theme
{
   sf::Color background;
   sf::Color panel_fill;
   sf::Color panel_outline;

   sf::Color text_primary;
   sf::Color text_secondary;
   sf::Color text_muted;
   sf::Color text_error;
   sf::Color text_title; // the name of the running exercise

   sf::Color staff;
   sf::Color clef;
   sf::Color ledger;
   sf::Color note;
   sf::Color glow;
   sf::Color hot_glow; // during a long streak
   sf::Color ghost;

   // The fretboard.
   sf::Color board;
   sf::Color fret;
   sf::Color string;
   sf::Color inlay;
   sf::Color marker;
   // The heatmap runs from fast, close to the board, to slow, which stands out.
   sf::Color heat_fast;
   sf::Color heat_slow;

   ButtonColors disabled;
   ButtonPalette standard;
   ButtonPalette primary;
};

// Everything looks its colours up while drawing, so a change applies at once.
const Theme& current();
void set(ThemeName name);

} // namespace theme
