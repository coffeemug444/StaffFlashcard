#include "lockOnRing.hpp"

#include "ui/shapes.hpp"
#include "ui/staffView.hpp"

namespace
{

constexpr float MARGIN = 48.f; // from the center of the outermost notes
constexpr float THICKNESS = 4.f;
constexpr float FILL_SECONDS = 0.05f;
constexpr float BURST_SECONDS = 0.35f;
constexpr float BURST_GROWTH = 24.f;

} // namespace

void LockOnRing::update(
   const PracticeSession& session,
   float elapsed_seconds,
   ui::TimePoint now)
{
   if (session.targetNumber() != m_target_number)
   {
      if (m_target_number != 0 and not session.wasSkipped())
      {
         m_burst = m_circle;
         m_burst_time = now;
      }
      m_target_number = session.targetNumber();
      m_shown_progress = 0.f;
   }
   m_shown_progress =
      ui::approach(m_shown_progress, session.lockOnProgress(), FILL_SECONDS, elapsed_seconds);
   if (not session.notes().empty())
   {
      m_circle = {
         .center = StaffView::centerOf(session.notes()),
         .radius = (StaffView::heightOf(session.notes()) / 2.f) + MARGIN,
      };
   }
}

void LockOnRing::draw(sf::RenderTarget& target, sf::Color glow, ui::TimePoint now) const
{
   if (m_shown_progress > 0.01f)
   {
      ui::drawRing(
         target,
         m_circle.center,
         m_circle.radius,
         THICKNESS,
         m_shown_progress,
         glow,
         ui::faded(glow, 0.15f));
   }

   const float burst = ui::progressSince(m_burst_time, BURST_SECONDS, now);
   if (m_burst.radius > 0.f and burst < 1.f)
   {
      const float radius = m_burst.radius + (BURST_GROWTH * ui::easeOut(burst));
      const sf::Color color = ui::faded(glow, 1.f - burst);
      ui::drawRing(
         target, m_burst.center, radius, THICKNESS, 1.f, color, sf::Color::Transparent);
   }
}
