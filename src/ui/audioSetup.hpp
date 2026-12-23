#pragma once

#include "ui/interactive.hpp"
#include "ui/text.hpp"
#include "ui/widgets.hpp"

#include <SFML/Graphics.hpp>

#include <functional>
#include <string>
#include <vector>

// The screen for choosing an audio input device.
class AudioSetup : public Interactive
{
public:
   explicit AudioSetup(std::function<void(const std::string&)> pick_device);

   // Must not be called from the pick_device callback, because it replaces the
   // button that is being clicked.
   void setDevices(const std::vector<std::string>& devices);
   // Replaces the instructions until the devices are set again.
   void showError(const std::string& message);

   void mouseMoved(sf::Vector2f pos) override;
   void mouseDown(sf::Vector2f pos) override;
   void mouseUp(sf::Vector2f pos) override;
   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
   void setSubtitle(const std::string& text, ui::Label::ColorRole color);

   std::function<void(const std::string&)> m_pick_device;
   std::vector<Button> m_buttons;
   ui::Label m_title;
   ui::Label m_subtitle;
   ui::Label m_empty_label;
};
