#pragma once

#include "audio/pitch.hpp"
#include "ui/animation.hpp"
#include "ui/interactive.hpp"
#include "ui/text.hpp"
#include "ui/widgets.hpp"

#include <SFML/Graphics.hpp>

#include <functional>

// Tunes the open strings: a string that vibrates with the input level, above
// a scale that shows how far the closest string is out of tune.
class TunerScreen : public Interactive
{
public:
   explicit TunerScreen(std::function<void()> back);

   // Call this when the screen is opened.
   void reset(ui::TimePoint now);
   // Call this once per frame.
   void update(const PitchReading& reading, ui::TimePoint now);

   void mouseMoved(sf::Vector2f pos) override;
   void mouseDown(sf::Vector2f pos) override;
   void mouseUp(sf::Vector2f pos) override;
   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
   void drawVibratingString(sf::RenderTarget& target) const;
   void drawStringNames(sf::RenderTarget& target) const;
   void drawScale(sf::RenderTarget& target) const;
   bool isInTune() const;

   ui::TimePoint m_now;
   float m_level{0.f};
   float m_phase{0.f};
   // The last string that was heard. It fades when it falls silent.
   StringTuning m_tuning{.string = 0, .cents = 0.f};
   float m_opacity{0.f};
   ui::TimePoint m_last_heard;

   ui::Label m_title;
   ui::Label m_subtitle;
   Button m_back_button;
};
