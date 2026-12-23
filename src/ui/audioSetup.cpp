#include "audioSetup.hpp"

#include "ui/text.hpp"
#include "ui/theme.hpp"

#include <algorithm>
#include <utility>

namespace
{

constexpr float PADDING = 22.f;
constexpr float MIN_WIDTH = 420.f;
constexpr float TITLE_TOP = 18.f;
constexpr float SUBTITLE_TOP = 56.f;
constexpr float LIST_TOP = 94.f;

float widthOf(const sf::Text& text)
{
   return text.getGlobalBounds().size.x;
}

} // namespace

AudioSetup::AudioSetup(std::function<void(const std::string&)> pick_device)
   : m_pick_device{std::move(pick_device)}
   , m_title{ui::makeText("Audio Input", 30, theme::TEXT_PRIMARY, true)}
   , m_subtitle{ui::makeText("", 16, theme::TEXT_SECONDARY)}
   , m_empty_label{ui::makeText("No audio input devices found.", 18, theme::TEXT_SECONDARY)}
{
   setDevices({});
}

void AudioSetup::setDevices(const std::vector<std::string>& devices)
{
   m_buttons.clear();
   m_buttons.reserve(devices.size());
   for (const std::string& device : devices)
   {
      m_buttons.emplace_back(device, [this, device] { m_pick_device(device); });
   }
   setSubtitle("Choose the input connected to your guitar.", theme::TEXT_SECONDARY);
}

void AudioSetup::showError(const std::string& message)
{
   setSubtitle(message, theme::TEXT_ERROR);
}

void AudioSetup::setSubtitle(const std::string& text, sf::Color color)
{
   m_subtitle.setString(text);
   m_subtitle.setFillColor(color);
   layOut();
}

void AudioSetup::layOut()
{
   ui::placeLeft(m_title, PADDING, TITLE_TOP);
   ui::placeLeft(m_subtitle, PADDING, SUBTITLE_TOP);
   ui::placeLeft(m_empty_label, PADDING, LIST_TOP);

   float content_width = std::max({
      MIN_WIDTH - (2.f * PADDING),
      widthOf(m_title),
      widthOf(m_subtitle),
      widthOf(m_empty_label),
   });
   for (const Button& button : m_buttons)
   {
      content_width = std::max(content_width, button.getSize().x);
   }

   float bottom = LIST_TOP;
   if (m_buttons.empty())
   {
      bottom += m_empty_label.getGlobalBounds().size.y;
   }
   for (Button& button : m_buttons)
   {
      if (&button != &m_buttons.front())
      {
         bottom += ui::BUTTON_GAP;
      }
      button.setSize({content_width, ui::BUTTON_HEIGHT});
      button.setPosition({PADDING, bottom});
      bottom += ui::BUTTON_HEIGHT;
   }
   m_size = {content_width + (2.f * PADDING), bottom + PADDING};
}

void AudioSetup::mouseMoved(sf::Vector2f pos)
{
   for (Button& button : m_buttons)
   {
      button.mouseMoved(pos);
   }
}

void AudioSetup::mouseDown(sf::Vector2f pos)
{
   for (Button& button : m_buttons)
   {
      button.mouseDown(pos);
   }
}

void AudioSetup::mouseUp(sf::Vector2f pos)
{
   for (Button& button : m_buttons)
   {
      button.mouseUp(pos);
   }
}

void AudioSetup::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
   target.draw(m_title, states);
   target.draw(m_subtitle, states);
   if (m_buttons.empty())
   {
      target.draw(m_empty_label, states);
   }
   for (const Button& button : m_buttons)
   {
      target.draw(button, states);
   }
}
