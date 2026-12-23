#pragma once

#include "ui/interactive.hpp"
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

   sf::Vector2f size() const { return m_size; }

   void mouseMoved(sf::Vector2f pos) override;
   void mouseDown(sf::Vector2f pos) override;
   void mouseUp(sf::Vector2f pos) override;
   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
   void setSubtitle(const std::string& text, sf::Color color);
   void layOut();

   std::function<void(const std::string&)> m_pick_device;
   std::vector<Button> m_buttons;
   sf::Text m_title;
   sf::Text m_subtitle;
   sf::Text m_empty_label;
   sf::Vector2f m_size;
};
