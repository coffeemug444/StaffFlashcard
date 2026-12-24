#pragma once

#include <SFML/Graphics/Texture.hpp>

// A white note head blurred at several widths, to be tinted and drawn behind
// a note: bright next to the note, with a wide, smooth falloff. The note is at
// the center of the texture.
sf::Texture makeGlowTexture();
