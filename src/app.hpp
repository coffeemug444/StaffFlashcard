#pragma once

#include "audio/audioProcessor.hpp"
#include "audio/detectionChannel.hpp"
#include "game/holdGesture.hpp"
#include "game/practiceHistory.hpp"
#include "game/practiceSession.hpp"
#include "game/settings.hpp"
#include "ui/audioSetup.hpp"
#include "ui/staffSetup.hpp"
#include "ui/staffView.hpp"
#include "ui/summaryScreen.hpp"
#include "ui/widgets.hpp"

#include <SFML/Graphics.hpp>

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

// Owns the window and switches between the audio setup, the practice setup,
// and the running practice session.
class App
{
public:
   App();

   void run();

private:
   using Clock = std::chrono::steady_clock;

   enum class Stage : std::uint8_t
   {
      AUDIO_SETUP,
      PRACTICE_SETUP,
      RUNNING,
      SUMMARY
   };

   void pollEvents();
   // Calls a mouse handler of everything on screen.
   void sendToWidgets(void (Interactive::*handler)(sf::Vector2f), sf::Vector2i pixel);
   void handleKeyPressed(const sf::Event::KeyPressed& event);
   void draw();

   // Returns false, leaving the stage unchanged, if the device cannot be used.
   bool selectSavedDevice();
   void pickDevice(const std::string& device);

   void showAudioSetup();
   void showPracticeSetup();
   // The name identifies the exercise in the list of best scores.
   void startExercise(Exercise exercise, std::string name);
   void restartExercise();
   // Shows the summary, or the practice setup after a very short session.
   void finishExercise();
   void saveSettings() const;
   void saveHistory() const;

   // Starts recording if necessary. If that fails, returns to the audio setup
   // and returns false.
   bool listen();
   void stopListening();
   // Holding the open low E starts, plays again or skips, depending on the
   // stage. It does nothing while the note could be meant as an answer.
   void updateHoldGesture();
   bool isHoldGestureActive() const;
   void updateSession();
   void cheat();
   // Tells the audio thread to listen for the session's current notes.
   void publishTarget();

   // Changes the stage, or just the theme, with a short cross-fade.
   void switchStage(Stage stage);
   void toggleTheme();
   void beginTransition();
   void drawStage(sf::RenderTarget& target);
   void drawTransition();
   void drawHoldGesture(sf::RenderTarget& target) const;

   // The current screen, or nullptr while running.
   Interactive* currentScreen();

   Settings m_settings;
   sf::RenderWindow m_window;
   Button m_theme_button;
   sf::RenderTexture m_previous_frame;
   std::optional<Clock::time_point> m_transition_start;
   Stage m_stage{Stage::AUDIO_SETUP};

   PracticeHistory m_history;
   PracticeSession m_session; // uses m_history
   std::string m_exercise_name;
   DetectionChannel m_channel;
   AudioProcessor m_audio_processor; // uses m_channel
   bool m_listening{false};
   HoldGesture m_hold_gesture;

   AudioSetup m_audio_setup;
   StaffSetup m_staff_setup;
   StaffView m_staff_view;
   SummaryScreen m_summary_screen;
};
