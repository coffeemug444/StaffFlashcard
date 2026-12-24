#pragma once

#include <SFML/Graphics/Image.hpp>
#include <SFML/Window/ContextSettings.hpp>

// The icon of the window: a treble clef on a rounded tile, in the colours of
// the dark theme whichever theme is chosen, so that it is the same icon every
// time.
sf::Image makeWindowIcon(const sf::ContextSettings& settings);
