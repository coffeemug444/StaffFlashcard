#include "practiceScreen.hpp"

PracticeScreen::PracticeScreen(const PracticeSession& session)
   : m_session{session}
{
}

void PracticeScreen::reset(bool animate_notes, ui::TimePoint now)
{
   m_animate_notes = animate_notes;
   m_reacting_notes = {};
   update(now);
}

void PracticeScreen::update(ui::TimePoint now)
{
   m_now = now;
   m_reacting_notes.update(m_session, now);
}

void PracticeScreen::draw(sf::RenderTarget& target, sf::RenderStates /*states*/) const
{
   StaffView::Style style;
   if (m_animate_notes)
   {
      style.transform = m_reacting_notes.arrivalTransform(m_now);
      style.opacity = m_reacting_notes.arrivalOpacity(m_now);
   }
   m_staff_view.draw(target, m_session, style, m_now);
   if (m_animate_notes)
   {
      m_reacting_notes.drawDeparture(target, m_now);
   }
}
