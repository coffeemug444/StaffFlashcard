#pragma once

#include "audio/noteDetector.hpp"
#include "game/practiceSession.hpp"
#include "game/settings.hpp"
#include "ui/animation.hpp"
#include "ui/effects/liveString.hpp"
#include "ui/effects/lockOnRing.hpp"
#include "ui/effects/reactingNotes.hpp"
#include "ui/effects/streakHeat.hpp"
#include "ui/interactive.hpp"
#include "ui/staffView.hpp"
#include "ui/text.hpp"
#include "ui/widgets.hpp"

#include <array>
#include <functional>

// The running session: the staff, and prototype effects that can be switched
// on and off while playing.
class PracticeScreen : public Interactive
{
public:
   // The session must outlive the screen.
   PracticeScreen(
      const PracticeSession& session,
      const EffectSettings& effects,
      std::function<void(const EffectSettings&)> effects_changed);

   // Call this when a session starts.
   void reset(ui::TimePoint now);
   // Call this once per frame, after the session has been updated.
   void update(const Detection& detection, ui::TimePoint now);

   void mouseMoved(sf::Vector2f pos) override;
   void mouseDown(sf::Vector2f pos) override;
   void mouseUp(sf::Vector2f pos) override;
   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
   EffectSettings readCheckboxes() const;

   const PracticeSession& m_session;
   EffectSettings m_effects;
   std::function<void(const EffectSettings&)> m_effects_changed;
   ui::TimePoint m_now;

   StaffView m_staff_view;
   // Updated even while switched off, so that they start in the right state.
   ReactingNotes m_reacting_notes;
   LockOnRing m_lock_on_ring;
   StreakHeat m_streak_heat;
   LiveString m_live_string;

   ui::Label m_panel_title;
   std::array<Checkbox, 4> m_checkboxes; // ordered like EffectSettings
};
