#include "reactingNotes.hpp"

#include "ui/staffView.hpp"
#include "ui/theme.hpp"

#include <numbers>

namespace
{

// Together these fit into the pause before guesses count again.
constexpr float DEPARTURE_SECONDS = 0.45f;
constexpr float ARRIVAL_SECONDS = 0.4f;

constexpr float POP_SCALE = 0.3f;
constexpr float POP_PART = 0.35f; // of the departure
constexpr float FLIGHT_HEIGHT = 150.f;
constexpr float DROP_HEIGHT = 70.f;
constexpr float ARRIVAL_DISTANCE = 120.f;

} // namespace

void ReactingNotes::update(const PracticeSession& session, ui::TimePoint now)
{
   if (session.targetNumber() != m_target_number)
   {
      m_departing = m_target_number == 0 ? std::vector<SpelledNote>{} : m_notes;
      m_skipped = session.wasSkipped();
      m_target_number = session.targetNumber();
      m_change_time = now;
   }
   m_notes = session.notes();
}

float ReactingNotes::arrival(ui::TimePoint now) const
{
   return ui::easeOut(ui::progressSince(m_change_time, ARRIVAL_SECONDS, now));
}

sf::Transform ReactingNotes::arrivalTransform(ui::TimePoint now) const
{
   sf::Transform transform;
   transform.translate({ARRIVAL_DISTANCE * (1.f - arrival(now)), 0.f});
   return transform;
}

float ReactingNotes::arrivalOpacity(ui::TimePoint now) const
{
   return arrival(now);
}

void ReactingNotes::drawDeparture(
   sf::RenderTarget& target,
   sf::Color glow,
   ui::TimePoint now) const
{
   const float progress = ui::progressSince(m_change_time, DEPARTURE_SECONDS, now);
   if (m_departing.empty() or progress >= 1.f)
   {
      return;
   }

   const theme::Theme& theme = theme::current();
   sf::Transform transform;
   sf::Color color = theme.text_muted;
   if (m_skipped)
   {
      transform.translate({0.f, DROP_HEIGHT * progress * progress});
   }
   else
   {
      const float pop =
         std::sin(std::min(progress / POP_PART, 1.f) * std::numbers::pi_v<float>);
      const float scale = 1.f + (POP_SCALE * pop);
      transform.translate({0.f, -FLIGHT_HEIGHT * progress * progress});
      transform.scale({scale, scale}, StaffView::centerOf(m_departing));
      color = ui::mixColors(theme.note, glow, 0.5f);
   }
   StaffView::drawNotes(target, m_departing, ui::faded(color, 1.f - progress), transform);
}
