#pragma once

#include "audio/noteDetector.hpp"

#include <SFML/Graphics.hpp>

// A string that vibrates with the input level, above a scale that shows how
// far a single note is out of tune.
class LiveString
{
public:
   void update(const Detection& detection, float elapsed_seconds);
   void draw(sf::RenderTarget& target, const sf::FloatRect& area) const;

private:
   float m_level{0.f};
   float m_phase{0.f};
   float m_cents{0.f};
   float m_cents_opacity{0.f};
};
