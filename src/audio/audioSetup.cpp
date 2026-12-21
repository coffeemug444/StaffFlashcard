#include "audioSetup.hpp"

#include "audioProcessor.hpp"
#include "bs_assert.hpp"

#include <algorithm>
#include <fstream>

AudioSetup::AudioSetup(
   const std::function<void(const std::string&)>& pick_audio_device,
   const std::function<void(const sf::Vector2f&)>& resize_callback)
   : m_pick_audio_device_callback{pick_audio_device}
   , m_resize_callback{resize_callback}
{
   std::string saved_device;
   {
      std::ifstream file("saved_device.dat");
      bs_assert(file.good());
      std::getline(file, saved_device);
   }

   if (std::ranges::contains(AudioProcessor::getAvailableDevices(), saved_device))
   {
      pick_audio_device(saved_device);
      return;
   }

   setupButtons();
}

void AudioSetup::setupButtons()
{
   const std::vector<std::string> devices = AudioProcessor::getAvailableDevices();
   m_buttons.clear();
   m_buttons.reserve(devices.size());
   for (const std::string& device : devices)
   {
      m_buttons.emplace_back(device, std::bind_front(m_pick_audio_device_callback, device));
   }

   constexpr float PADDING = 10.f;
   constexpr float ROW_HEIGHT = ui::BUTTON_HEIGHT + ui::BUTTON_GAP;

   float longest = 0.f;
   for (std::size_t i = 0; i < m_buttons.size(); ++i)
   {
      Button& button = m_buttons.at(i);
      button.move({PADDING, PADDING + (static_cast<float>(i) * ROW_HEIGHT)});
      longest = std::max(longest, button.getSize().x);
   }

   const float height =
      (2.f * PADDING) + (static_cast<float>(m_buttons.size()) * ui::BUTTON_HEIGHT)
      + (m_buttons.empty() ? 0.f
                           : static_cast<float>(m_buttons.size() - 1) * ui::BUTTON_GAP);
   m_resize_callback({longest + (2.f * PADDING), height});
}

void AudioSetup::mouseMoved(const sf::Vector2f& pos)
{
   for (Button& button : m_buttons)
   {
      button.mouseMoved(pos);
   }
}

void AudioSetup::mouseDown(const sf::Vector2f& pos)
{
   for (Button& button : m_buttons)
   {
      button.mouseDown(pos);
   }
}

void AudioSetup::mouseUp(const sf::Vector2f& pos)
{
   for (Button& button : m_buttons)
   {
      button.mouseUp(pos);
   }
}

void AudioSetup::draw(sf::RenderTarget& target, sf::RenderStates /*states*/) const
{
   for (const Button& button : m_buttons)
   {
      target.draw(button);
   }
}
