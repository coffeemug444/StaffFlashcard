#include "audioSetup.hpp"

#include "audioProcessor.hpp"
#include "bs_assert.hpp"
#include "ui/text.hpp"
#include "ui/theme.hpp"

#include <algorithm>
#include <fstream>

namespace
{

constexpr float PADDING = 22.f;
constexpr float MIN_WIDTH = 420.f;
constexpr float TITLE_TOP = 18.f;
constexpr float SUBTITLE_TOP = 56.f;
constexpr float LIST_TOP = 94.f;

} // namespace

AudioSetup::AudioSetup(
   const std::function<void(const std::string&)>& pick_audio_device,
   const std::function<void(const sf::Vector2f&)>& resize_callback)
   : m_pick_audio_device_callback{pick_audio_device}
   , m_resize_callback{resize_callback}
   , m_title{ui::makeText("Audio Input", 30, theme::TEXT_PRIMARY, true)}
   , m_subtitle{ui::makeText(
        "Choose the input connected to your guitar.", 16, theme::TEXT_SECONDARY)}
   , m_empty_label{ui::makeText(
        "No audio input devices found.", 18, theme::TEXT_SECONDARY)}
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

   float longest_button = 0.f;
   for (const std::string& device : devices)
   {
      m_buttons.emplace_back(device, std::bind_front(m_pick_audio_device_callback, device));
      longest_button = std::max(longest_button, m_buttons.back().getSize().x);
   }

   ui::placeLeft(m_title, PADDING, TITLE_TOP);
   ui::placeLeft(m_subtitle, PADDING, SUBTITLE_TOP);
   const float header_width = std::max(
      m_title.getGlobalBounds().size.x,
      m_subtitle.getGlobalBounds().size.x);
   const float empty_width = m_empty_label.getGlobalBounds().size.x;
   const float content_width = std::max({
      MIN_WIDTH - (2.f * PADDING),
      longest_button,
      header_width,
      empty_width,
   });
   const float window_width = content_width + (2.f * PADDING);

   float bottom = LIST_TOP;
   if (m_buttons.empty())
   {
      ui::placeLeft(m_empty_label, PADDING, LIST_TOP);
      bottom += m_empty_label.getGlobalBounds().size.y;
   }
   else
   {
      constexpr float row_height = ui::BUTTON_HEIGHT + ui::BUTTON_GAP;
      for (std::size_t i = 0; i < m_buttons.size(); ++i)
      {
         Button& button = m_buttons.at(i);
         button.setSize({content_width, ui::BUTTON_HEIGHT});
         button.setPosition({
            PADDING,
            LIST_TOP + (static_cast<float>(i) * row_height),
         });
      }
      const float count = static_cast<float>(m_buttons.size());
      bottom += (count * ui::BUTTON_HEIGHT) + ((count - 1.f) * ui::BUTTON_GAP);
   }

   m_resize_callback({window_width, bottom + PADDING});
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
   target.draw(m_title);
   target.draw(m_subtitle);
   if (m_buttons.empty())
   {
      target.draw(m_empty_label);
      return;
   }
   for (const Button& button : m_buttons)
   {
      target.draw(button);
   }
}
