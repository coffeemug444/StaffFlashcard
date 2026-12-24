#pragma once

#include "game/practiceSession.hpp"
#include "ui/animation.hpp"
#include "ui/screen.hpp"
#include "views/reactingNotes.hpp"
#include "views/staffView.hpp"

// The running session.
class PracticeScreen : public Screen
{
public:
   // The session must outlive the screen.
   explicit PracticeScreen(const PracticeSession& session);

   // Call this when a session starts.
   void reset(ui::TimePoint now);
   // Call this once per frame, after the session has been updated.
   void update(ui::TimePoint now);

   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
   // It is played, not clicked.
   std::vector<Interactive*> widgets() override { return {}; }

   const PracticeSession& m_session;
   ui::TimePoint m_now;
   StaffView m_staff_view;
   ReactingNotes m_reacting_notes;
};
