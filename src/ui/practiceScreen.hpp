#pragma once

#include "game/practiceSession.hpp"
#include "ui/animation.hpp"
#include "ui/interactive.hpp"
#include "ui/reactingNotes.hpp"
#include "ui/staffView.hpp"

// The running session.
class PracticeScreen : public Interactive
{
public:
   // The session must outlive the screen.
   explicit PracticeScreen(const PracticeSession& session);

   // Call this when a session starts.
   void reset(bool animate_notes, ui::TimePoint now);
   // Call this once per frame, after the session has been updated.
   void update(ui::TimePoint now);

   void mouseMoved(sf::Vector2f /*pos*/) override {}
   void mouseDown(sf::Vector2f /*pos*/) override {}
   void mouseUp(sf::Vector2f /*pos*/) override {}
   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
   const PracticeSession& m_session;
   bool m_animate_notes{true};
   ui::TimePoint m_now;
   StaffView m_staff_view;
   ReactingNotes m_reacting_notes;
};
