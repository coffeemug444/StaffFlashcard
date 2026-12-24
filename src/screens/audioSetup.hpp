#pragma once

#include "ui/animation.hpp"
#include "ui/screen.hpp"
#include "ui/text.hpp"
#include "ui/widgets.hpp"

#include <SFML/Graphics.hpp>

#include <functional>
#include <string>
#include <vector>

// The screen for choosing an audio input device. A chosen device is listened
// to, and its input level shown, before going on.
class AudioSetup : public Screen
{
public:
   AudioSetup(
      std::function<void(const std::string&)> pick_device,
      std::function<void()> proceed);

   // Forgets the device that is listened to.
   void setDevices(const std::vector<std::string>& devices);
   // Replaces the instructions until the devices are set again.
   void showError(const std::string& message);
   // Shows the input level of the device and offers to go on.
   void setListening(const std::string& device, ui::TimePoint now);
   bool isListening() const { return m_listening; }
   // Call this once per frame while listening, with a level from 0 to 1.
   void update(float level, ui::TimePoint now);

   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
   std::vector<Interactive*> widgets() override;
   void setCanContinue(bool listening);
   void setSubtitle(const std::string& text, ui::Label::ColorRole color);
   void drawMeter(sf::RenderTarget& target) const;

   std::function<void(const std::string&)> m_pick_device;
   std::vector<Button> m_buttons;
   Button m_continue_button;
   ui::Label m_title;
   ui::Label m_subtitle;
   ui::Label m_empty_label;
   ui::Label m_meter_label;

   bool m_listening{false};
   float m_level{0.f};
   float m_peak{0.f}; // falls back slowly
   ui::TimePoint m_now;
};
