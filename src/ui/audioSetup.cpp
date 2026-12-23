#include "audioSetup.hpp"

#include "ui/canvas.hpp"

#include <algorithm>
#include <utility>

namespace
{

constexpr float LEFT = ui::CANVAS_MARGIN;
constexpr float WIDTH = ui::CANVAS_SIZE.x - (2.f * LEFT);
constexpr float TITLE_TOP = 32.f;
constexpr float SUBTITLE_TOP = 74.f;
constexpr float LIST_TOP = 128.f;
constexpr std::size_t MAX_ROWS = 9;

} // namespace

AudioSetup::AudioSetup(std::function<void(const std::string&)> pick_device)
   : m_pick_device{std::move(pick_device)}
   , m_title{"Audio Input", 30.f, &theme::Theme::text_primary, true}
   , m_subtitle{"", 16.f, &theme::Theme::text_secondary}
   , m_empty_label{"No audio input devices found.", 18.f, &theme::Theme::text_secondary}
{
   m_title.placeLeft(LEFT, TITLE_TOP);
   m_empty_label.placeLeft(LEFT, LIST_TOP);
   setDevices({});
}

void AudioSetup::setDevices(const std::vector<std::string>& devices)
{
   // Fill columns from the top, adding columns when there are many devices.
   const std::size_t columns = std::max<std::size_t>(1, (devices.size() + MAX_ROWS - 1) / MAX_ROWS);
   const float column_step = (WIDTH + ui::BUTTON_GAP) / static_cast<float>(columns);

   m_buttons.clear();
   m_buttons.reserve(devices.size());
   for (const std::string& device : devices)
   {
      const std::size_t index = m_buttons.size();
      Button& button = m_buttons.emplace_back(
         device,
         [this, device] { m_pick_device(device); },
         sf::Vector2f{column_step - ui::BUTTON_GAP, ui::BUTTON_HEIGHT});
      button.setPosition({
         LEFT + (static_cast<float>(index / MAX_ROWS) * column_step),
         LIST_TOP
            + (static_cast<float>(index % MAX_ROWS) * (ui::BUTTON_HEIGHT + ui::BUTTON_GAP)),
      });
   }
   setSubtitle("Choose the input connected to your guitar.", &theme::Theme::text_secondary);
}

void AudioSetup::showError(const std::string& message)
{
   setSubtitle(message, &theme::Theme::text_error);
}

void AudioSetup::setSubtitle(const std::string& text, ui::Label::ColorRole color)
{
   m_subtitle.setString(text);
   m_subtitle.setColor(color);
   m_subtitle.placeLeft(LEFT, SUBTITLE_TOP);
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
