#include "practiceScreen.hpp"

#include "ui/theme.hpp"

#include <utility>

namespace
{

constexpr float PANEL_LEFT = 762.f;
constexpr float PANEL_TITLE_TOP = 96.f;
constexpr float CHECKBOX_TOP = 124.f;
constexpr float CHECKBOX_STEP = 36.f;
constexpr sf::FloatRect LIVE_STRING_AREA{{PANEL_LEFT, 300.f}, {158.f, 90.f}};

} // namespace

PracticeScreen::PracticeScreen(
   const PracticeSession& session,
   const EffectSettings& effects,
   std::function<void(const EffectSettings&)> effects_changed)
   : m_session{session}
   , m_effects{effects}
   , m_effects_changed{std::move(effects_changed)}
   , m_panel_title{"Effects", 15.f, &theme::Theme::text_muted, true}
   , m_checkboxes{
        Checkbox{"Reacting notes"},
        Checkbox{"Lock-on ring"},
        Checkbox{"Streak heat"},
        Checkbox{"Live string"}}
{
   m_panel_title.placeLeft(PANEL_LEFT, PANEL_TITLE_TOP);
   const std::array checked = {
      effects.reacting_notes, effects.lock_on_ring, effects.streak_heat, effects.live_string};
   for (std::size_t i = 0; i < m_checkboxes.size(); ++i)
   {
      m_checkboxes.at(i).setPosition(
         {PANEL_LEFT, CHECKBOX_TOP + (static_cast<float>(i) * CHECKBOX_STEP)});
      m_checkboxes.at(i).setChecked(checked.at(i));
   }
}

void PracticeScreen::reset(ui::TimePoint now)
{
   m_reacting_notes = {};
   m_lock_on_ring = {};
   m_streak_heat = {};
   m_live_string = {};
   m_now = now;
   update({}, now);
}

void PracticeScreen::update(const Detection& detection, ui::TimePoint now)
{
   const float elapsed = std::chrono::duration<float>{now - m_now}.count();
   m_now = now;
   m_reacting_notes.update(m_session, now);
   m_lock_on_ring.update(m_session, elapsed, now);
   m_streak_heat.update(m_session.streak(), elapsed);
   m_live_string.update(detection, elapsed);
}

EffectSettings PracticeScreen::readCheckboxes() const
{
   return {
      .reacting_notes = m_checkboxes.at(0).checked(),
      .lock_on_ring = m_checkboxes.at(1).checked(),
      .streak_heat = m_checkboxes.at(2).checked(),
      .live_string = m_checkboxes.at(3).checked(),
   };
}

void PracticeScreen::mouseMoved(sf::Vector2f pos)
{
   for (Checkbox& checkbox : m_checkboxes)
   {
      checkbox.mouseMoved(pos);
   }
}

void PracticeScreen::mouseDown(sf::Vector2f pos)
{
   for (Checkbox& checkbox : m_checkboxes)
   {
      checkbox.mouseDown(pos);
   }
}

void PracticeScreen::mouseUp(sf::Vector2f pos)
{
   for (Checkbox& checkbox : m_checkboxes)
   {
      checkbox.mouseUp(pos);
   }
   const EffectSettings effects = readCheckboxes();
   if (effects != m_effects)
   {
      m_effects = effects;
      m_effects_changed(m_effects);
   }
}

void PracticeScreen::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
   StaffView::Style style{.glow = theme::current().glow};
   if (m_effects.streak_heat)
   {
      style.glow = m_streak_heat.glow();
   }
   if (m_effects.reacting_notes)
   {
      style.transform = m_reacting_notes.arrivalTransform(m_now);
      style.opacity = m_reacting_notes.arrivalOpacity(m_now);
   }

   m_staff_view.draw(target, m_session, style, m_now);
   if (m_effects.reacting_notes)
   {
      m_reacting_notes.drawDeparture(target, style.glow, m_now);
   }
   if (m_effects.lock_on_ring)
   {
      m_lock_on_ring.draw(target, style.glow, m_now);
   }
   if (m_effects.live_string)
   {
      m_live_string.draw(target, LIVE_STRING_AREA);
   }

   target.draw(m_panel_title, states);
   for (const Checkbox& checkbox : m_checkboxes)
   {
      target.draw(checkbox, states);
   }
}
