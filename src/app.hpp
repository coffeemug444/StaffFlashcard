#pragma once

#include "audio/audioProcessor.hpp"
#include "audio/detectionChannel.hpp"
#include "game/practiceSession.hpp"
#include "ui/audioSetup.hpp"
#include "ui/staffSetup.hpp"
#include "ui/staffView.hpp"

#include <SFML/Graphics.hpp>

#include <cstdint>
#include <string>

// Owns the window and switches between the audio setup, the practice setup,
// and the running practice session.
class App
{
public:
   App();

   void run();

private:
   enum class Stage : std::uint8_t
   {
      AUDIO_SETUP,
      PRACTICE_SETUP,
      RUNNING
   };

   void pollEvents();
   void handleKeyPressed(const sf::Event::KeyPressed& event);
   void draw();

   // Returns false, leaving the stage unchanged, if the device cannot be used.
   bool selectSavedDevice();
   void pickDevice(const std::string& device);

   void showAudioSetup();
   void showPracticeSetup();
   void startExercise(Exercise exercise);

   void updateSession();
   void cheat();
   // Tells the audio thread to listen for the session's current notes.
   void publishTarget();

   void setViewSize(sf::Vector2f size);
   // The current screen, or nullptr while running.
   Interactive* currentScreen();

   sf::RenderWindow m_window;
   Stage m_stage{Stage::AUDIO_SETUP};

   PracticeSession m_session;
   DetectionChannel m_channel;
   AudioProcessor m_audio_processor; // uses m_channel

   AudioSetup m_audio_setup;
   StaffSetup m_staff_setup;
   StaffView m_staff_view;
};
