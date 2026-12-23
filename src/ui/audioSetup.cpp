#include "audioSetup.hpp"

#include "ui/canvas.hpp"
#include "ui/shapes.hpp"

#include <algorithm>
#include <utility>

namespace
{

constexpr float LEFT = ui::CANVAS_MARGIN;
constexpr float WIDTH = ui::CANVAS_SIZE.x - (2.f * LEFT);
constexpr float TITLE_TOP = 32.f;
constexpr float SUBTITLE_TOP = 74.f;
constexpr float LIST_TOP = 128.f;
constexpr std::size_t MAX_ROWS = 8; // above the footer
constexpr float FOOTER_TOP = 564.f;
constexpr sf::Vector2f CONTINUE_BUTTON_SIZE{200.f, ui::BUTTON_HEIGHT};

constexpr sf::FloatRect METER{{LEFT, FOOTER_TOP + 24.f}, {420.f, 14.f}};
constexpr float METER_LABEL_TOP = FOOTER_TOP - 2.f;
constexpr float LEVEL_SECONDS = 0.06f;
constexpr float PEAK_SECONDS = 1.2f;
constexpr float PEAK_WIDTH = 3.f;

} // namespace

AudioSetup::AudioSetup(
   std::function<void(const std::string&)> pick_device,
   std::function<void()> proceed)
   : m_pick_device{std::move(pick_device)}
   , m_continue_button{
        "Continue", std::move(proceed), CONTINUE_BUTTON_SIZE, ui::ButtonStyle::PRIMARY}
   , m_title{"Audio Input", 30.f, &theme::Theme::text_primary, true}
   , m_subtitle{"", 16.f, &theme::Theme::text_secondary}
   , m_empty_label{"No audio input devices found.", 18.f, &theme::Theme::text_secondary}
   , m_meter_label{"", 15.f, &theme::Theme::text_secondary}
{
   m_title.placeLeft(LEFT, TITLE_TOP);
   m_empty_label.placeLeft(LEFT, LIST_TOP);
   m_continue_button.setPosition(
      {LEFT + WIDTH - CONTINUE_BUTTON_SIZE.x, FOOTER_TOP});
   setDevices({});
}

void AudioSetup::setDevices(const std::vector<std::string>& devices)
{
   // Fill columns from the top, adding columns when there are many devices.
   const std::size_t columns = std::max<std::size_t>(1, (devices.size() + MAX_ROWS - 1) / MAX_ROWS);
   const float column_step = (WIDTH + ui::BUTTON_GAP) / static_cast<float>(columns);

   m_listening = false;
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
   m_listening = false;
   setSubtitle(message, &theme::Theme::text_error);
}

void AudioSetup::setListening(const std::string& device, ui::TimePoint now)
{
   m_listening = true;
   m_level = 0.f;
   m_peak = 0.f;
   m_now = now;
   setSubtitle(
      "Play a note. If the level moves, this is the right input.",
      &theme::Theme::text_secondary);
   m_meter_label.setString("Input level of " + device);
   m_meter_label.placeLeft(LEFT, METER_LABEL_TOP);
}

void AudioSetup::update(float level, ui::TimePoint now)
{
   const float elapsed = std::chrono::duration<float>{now - m_now}.count();
   m_now = now;
   m_level = ui::approach(m_level, std::clamp(level, 0.f, 1.f), LEVEL_SECONDS, elapsed);
   m_peak = std::max(m_level, ui::approach(m_peak, 0.f, PEAK_SECONDS, elapsed));
}

void AudioSetup::drawMeter(sf::RenderTarget& target) const
{
   const theme::Theme& theme = theme::current();
   ui::drawRoundedRect(
      target, METER, theme.panel_fill, theme.panel_outline, METER.size.y / 2.f);
   if (m_level > 0.01f)
   {
      const float width = std::max(METER.size.x * m_level, METER.size.y);
      ui::drawRoundedRect(
         target,
         {METER.position, {width, METER.size.y}},
         theme.glow,
         theme.glow,
         METER.size.y / 2.f);
   }
   if (m_peak > 0.01f)
   {
      sf::RectangleShape peak{{PEAK_WIDTH, METER.size.y}};
      peak.setPosition(
         {METER.position.x + ((METER.size.x - PEAK_WIDTH) * m_peak), METER.position.y});
      peak.setFillColor(theme.text_secondary);
      target.draw(peak);
   }
   target.draw(m_meter_label);
}

void AudioSetup::setSubtitle(const std::string& text, ui::Label::ColorRole color)
{
   m_subtitle.setString(text);
   m_subtitle.setColor(color);
   m_subtitle.placeLeft(LEFT, SUBTITLE_TOP);
}

void AudioSetup::mouseMoved(sf::Vector2f pos)
{
   // By index: picking a device may show an error, but never changes the list.
   for (std::size_t i = 0; i < m_buttons.size(); ++i)
   {
      m_buttons.at(i).mouseMoved(pos);
   }
   if (m_listening)
   {
      m_continue_button.mouseMoved(pos);
   }
}

void AudioSetup::mouseDown(sf::Vector2f pos)
{
   // By index: picking a device may show an error, but never changes the list.
   for (std::size_t i = 0; i < m_buttons.size(); ++i)
   {
      m_buttons.at(i).mouseDown(pos);
   }
   if (m_listening)
   {
      m_continue_button.mouseDown(pos);
   }
}

void AudioSetup::mouseUp(sf::Vector2f pos)
{
   // By index: picking a device may show an error, but never changes the list.
   for (std::size_t i = 0; i < m_buttons.size(); ++i)
   {
      m_buttons.at(i).mouseUp(pos);
   }
   if (m_listening)
   {
      m_continue_button.mouseUp(pos);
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
   if (m_listening)
   {
      drawMeter(target);
      target.draw(m_continue_button, states);
   }
}
