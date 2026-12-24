#include "practiceScreen.hpp"

PracticeScreen::PracticeScreen(const PracticeSession& session)
   : m_session{session}
{
}

void PracticeScreen::reset(ui::TimePoint now)
{
   m_reacting_notes = {};
   update(now);
}

void PracticeScreen::update(ui::TimePoint now)
{
   m_now = now;
   m_staff_view.update(m_session, now);
   m_reacting_notes.update(m_session, now);
}

void PracticeScreen::draw(sf::RenderTarget& target, sf::RenderStates /*states*/) const
{
   const StaffView::Style style{
      .transform = m_reacting_notes.arrivalTransform(m_now),
      .opacity = m_reacting_notes.arrivalOpacity(m_now),
      .arrival = m_reacting_notes.arrival(m_now),
   };
   m_staff_view.draw(target, m_session, style, m_now);
   // The notes of a piece stay on their sheet.
   if (not m_session.follows())
   {
      m_reacting_notes.drawDeparture(target, m_now);
   }
}
