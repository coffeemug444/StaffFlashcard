#include "tunerScreen.hpp"

#include "music/fretboard.hpp"
#include "ui/canvas.hpp"
#include "ui/shapes.hpp"
#include "ui/theme.hpp"

#include <cmath>
#include <format>
#include <numbers>
#include <string>
#include <utility>

namespace
{

constexpr float LEFT = ui::CANVAS_MARGIN;
constexpr float CENTER_X = ui::CANVAS_SIZE.x / 2.f;
constexpr float TITLE_TOP = 32.f;
constexpr float SUBTITLE_TOP = 74.f;
constexpr float FOOTER_TOP = 564.f;
constexpr sf::Vector2f BACK_BUTTON_SIZE{120.f, ui::BUTTON_HEIGHT};

constexpr float SCALE_WIDTH = 640.f;
constexpr float NAMES_Y = 160.f;
constexpr float NAME_STEP = 84.f;
constexpr sf::Vector2f NAME_SIZE{60.f, 52.f};
constexpr float STRING_Y = 294.f;
constexpr float MAX_AMPLITUDE = 56.f;
constexpr float STRING_THICKNESS = 4.f;
constexpr float SCALE_Y = 416.f;
constexpr float MESSAGE_TOP = 452.f;

constexpr float VIBRATIONS_PER_SECOND = 5.f;
constexpr float LEVEL_SECONDS = 0.08f;
constexpr float CENTS_SECONDS = 0.12f;
constexpr float FADE_SECONDS = 0.25f;
constexpr float KEEP_SECONDS = 1.5f;

constexpr float MAX_CENTS = 50.f;
constexpr float IN_TUNE_CENTS = 5.f;

void fillRect(sf::RenderTarget& target, sf::Vector2f center, sf::Vector2f size, sf::Color color)
{
   sf::RectangleShape shape{size};
   shape.setOrigin(size / 2.f);
   shape.setPosition(center);
   shape.setFillColor(color);
   target.draw(shape);
}

} // namespace

TunerScreen::TunerScreen(std::function<void()> back)
   : m_title{"Tuner", 30.f, &theme::Theme::text_primary, true}
   , m_subtitle{
        "Play one open string at a time. Standard tuning.",
        16.f,
        &theme::Theme::text_secondary}
   , m_back_button{"Back", std::move(back), BACK_BUTTON_SIZE}
{
   m_title.placeLeft(LEFT, TITLE_TOP);
   m_subtitle.placeLeft(LEFT, SUBTITLE_TOP);
   m_back_button.setPosition({LEFT, FOOTER_TOP});
}

void TunerScreen::reset(ui::TimePoint now)
{
   m_now = now;
   m_level = 0.f;
   m_opacity = 0.f;
   m_last_heard = {};
}

void TunerScreen::update(const PitchReading& reading, ui::TimePoint now)
{
   const float elapsed = std::chrono::duration<float>{now - m_now}.count();
   m_now = now;
   m_level = ui::approach(m_level, reading.level, LEVEL_SECONDS, elapsed);
   m_phase = std::fmod(m_phase + (VIBRATIONS_PER_SECOND * elapsed), 1.f);

   if (reading.frequency.has_value())
   {
      const StringTuning tuning = closestString(*reading.frequency);
      const bool same_string = tuning.string == m_tuning.string and m_opacity > 0.01f;
      m_tuning.cents = same_string
         ? ui::approach(m_tuning.cents, tuning.cents, CENTS_SECONDS, elapsed)
         : tuning.cents;
      m_tuning.string = tuning.string;
      m_last_heard = now;
   }
   const bool visible = ui::progressSince(m_last_heard, KEEP_SECONDS, now) < 1.f;
   m_opacity = ui::approach(m_opacity, visible ? 1.f : 0.f, FADE_SECONDS, elapsed);
}

bool TunerScreen::isInTune() const
{
   return std::abs(m_tuning.cents) <= IN_TUNE_CENTS;
}

void TunerScreen::mouseMoved(sf::Vector2f pos)
{
   m_back_button.mouseMoved(pos);
}

void TunerScreen::mouseDown(sf::Vector2f pos)
{
   m_back_button.mouseDown(pos);
}

void TunerScreen::mouseUp(sf::Vector2f pos)
{
   m_back_button.mouseUp(pos);
}

void TunerScreen::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
   target.draw(m_title, states);
   target.draw(m_subtitle, states);
   drawStringNames(target);
   drawVibratingString(target);
   drawScale(target);
   target.draw(m_back_button, states);
}

void TunerScreen::drawStringNames(sf::RenderTarget& target) const
{
   const theme::Theme& theme = theme::current();
   for (int string = 0; string < STRING_COUNT; ++string)
   {
      const float offset = static_cast<float>(string) - (STRING_COUNT - 1) / 2.f;
      const sf::Vector2f center{CENTER_X + (offset * NAME_STEP), NAMES_Y};
      if (string == m_tuning.string)
      {
         const sf::Color color = isInTune() ? theme.glow : theme.text_title;
         ui::drawRoundedRect(
            target,
            {center - (NAME_SIZE / 2.f), NAME_SIZE},
            ui::faded(color, 0.18f * m_opacity),
            ui::faded(color, m_opacity));
      }
      sf::Text name = ui::makeText(std::string{STRING_NAMES.at(string)}, 26.f, true);
      name.move(center - name.getGlobalBounds().getCenter());
      const float emphasis = string == m_tuning.string ? m_opacity : 0.f;
      name.setFillColor(ui::mixColors(theme.text_muted, theme.text_primary, emphasis));
      target.draw(name);
   }
}

// A standing wave between two fixed ends.
void TunerScreen::drawVibratingString(sf::RenderTarget& target) const
{
   constexpr int SEGMENTS = 96;
   constexpr float PI = std::numbers::pi_v<float>;
   const theme::Theme& theme = theme::current();
   const sf::Color ringing = isInTune() ? theme.glow : theme.note;
   const sf::Color color = ui::mixColors(theme.staff, ringing, m_opacity);
   const float amplitude = MAX_AMPLITUDE * m_level * std::cos(2.f * PI * m_phase);

   sf::VertexArray string{sf::PrimitiveType::TriangleStrip};
   for (int i = 0; i <= SEGMENTS; ++i)
   {
      const float part = static_cast<float>(i) / static_cast<float>(SEGMENTS);
      const sf::Vector2f point{
         CENTER_X + ((part - 0.5f) * SCALE_WIDTH),
         STRING_Y + (amplitude * std::sin(part * PI)),
      };
      const sf::Vector2f half_thickness{0.f, STRING_THICKNESS / 2.f};
      string.append({.position = point - half_thickness, .color = color});
      string.append({.position = point + half_thickness, .color = color});
   }
   target.draw(string);
}

void TunerScreen::drawScale(sf::RenderTarget& target) const
{
   constexpr float PER_CENT = SCALE_WIDTH / (2.f * MAX_CENTS);
   constexpr int TICK_CENTS = 10;
   const theme::Theme& theme = theme::current();

   fillRect(
      target,
      {CENTER_X, SCALE_Y},
      {2.f * IN_TUNE_CENTS * PER_CENT, 26.f},
      ui::faded(theme.glow, 0.22f));
   fillRect(target, {CENTER_X, SCALE_Y}, {SCALE_WIDTH, 2.f}, theme.text_muted);
   for (int cents = -static_cast<int>(MAX_CENTS); cents <= MAX_CENTS; cents += TICK_CENTS)
   {
      const float height = cents == 0 ? 26.f : 10.f;
      const float x = CENTER_X + (static_cast<float>(cents) * PER_CENT);
      fillRect(target, {x, SCALE_Y}, {2.f, height}, theme.text_muted);
   }
   if (m_opacity < 0.02f)
   {
      return;
   }

   constexpr float RADIUS = 10.f;
   const float shown_cents = std::clamp(m_tuning.cents, -MAX_CENTS, MAX_CENTS);
   sf::CircleShape dot{RADIUS};
   dot.setOrigin({RADIUS, RADIUS});
   dot.setPosition({CENTER_X + (shown_cents * PER_CENT), SCALE_Y});
   dot.setFillColor(ui::faded(isInTune() ? theme.glow : theme.text_title, m_opacity));
   target.draw(dot);

   if (m_opacity > 0.5f)
   {
      const bool sharp = m_tuning.cents > 0.f;
      ui::Label message{
         isInTune() ? "In tune"
                    : std::format(
                         "{:.0f} cents {}: {}",
                         std::abs(m_tuning.cents),
                         sharp ? "sharp" : "flat",
                         sharp ? "loosen" : "tighten"),
         22.f,
         &theme::Theme::text_primary,
         true};
      message.placeCentered(CENTER_X, MESSAGE_TOP);
      target.draw(message);
   }
}
