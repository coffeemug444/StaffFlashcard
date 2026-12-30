#pragma once

#include "audio/audioProcessor.hpp"
#include "audio/detectionChannel.hpp"
#include "game/practiceHistory.hpp"
#include "game/practiceSession.hpp"
#include "game/settings.hpp"
#include "pieceImporter.hpp"
#include "platform/savedFiles.hpp"
#include "screens/audioSetup.hpp"
#include "screens/homeScreen.hpp"
#include "screens/practiceScreen.hpp"
#include "screens/progressScreen.hpp"
#include "screens/staffSetup.hpp"
#include "screens/summaryScreen.hpp"
#include "screens/tunerScreen.hpp"
#include "ui/screen.hpp"

#include <SFML/Graphics.hpp>

#include <chrono>
#include <cstdint>
#include <functional>
#include <iosfwd>
#include <optional>
#include <string>
#include <string_view>

// Owns the window and switches between the audio setup, the home screen, the
// practice setup, the running practice session, its summary, the tuner and the
// progress screen.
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
      HOME,
      PRACTICE_SETUP,
      RUNNING,
      SUMMARY,
      TUNER,
      PROGRESS
   };

   void pollEvents();
   // Calls a mouse handler of everything on screen.
   void sendToWidgets(void (Interactive::*handler)(sf::Vector2f), sf::Vector2i pixel);
   void handleKeyPressed(const sf::Event::KeyPressed& event);
   // Keys that only work on the home screen or the practice setup. Returns
   // whether it was one.
   bool handleSetupKey(sf::Keyboard::Key key);
   // Remembers the window and the history, and closes.
   void close();
   void draw();

   // Returns false, leaving the stage unchanged, if the device cannot be used.
   bool selectSavedDevice();
   // Listens to the device on the audio setup, to show its input level.
   void pickDevice(const std::string& device);

   void showAudioSetup();
   void showHome();
   void showPracticeSetup();
   void openSection(PracticeSection section);
   // Back to the screen the tuner or the progress screen was opened from.
   void leaveTool();
   // The name identifies the exercise in the list of best scores.
   void startExercise(Exercise exercise, std::string name);
   void restartExercise();
   // Shows the summary, or the practice setup after a very short session.
   void finishExercise();
   void saveSettings();
   void saveHistory();
   void saveSelection(const PracticeSelection& selection);
   // Puts what `write` writes in a section of the saved file, and saves it.
   void save(std::string_view section, const std::function<void(std::ostream&)>& write);

   void showTuner();
   void showProgress();
   // Starts recording. If that fails, returns to the audio setup and returns
   // false.
   bool listen();
   // Shows how an import of a piece is going, and its outcome.
   void updateImport();
   void updateSession();
   void cheat();
   // Tells the audio thread to listen for the session's current notes.
   void publishTarget();

   // Changes the stage, or just the theme, with a short cross-fade.
   void switchStage(Stage stage);
   void toggleTheme();
   void toggleFullscreen();
   // Applies what a newly created window does not keep.
   void setUpWindow();
   // Keeps the size and position for the next start, unless it is fullscreen.
   void rememberWindow();
   void beginTransition();
   void drawStage(sf::RenderTarget& target);
   void drawTransition();

   Screen& currentScreen();

   SavedData m_saved; // read by the members below
   Settings m_settings;
   sf::RenderWindow m_window;
   sf::RenderTexture m_previous_frame;
   std::optional<Clock::time_point> m_transition_start;
   Stage m_stage{Stage::AUDIO_SETUP};
   Stage m_tool_opened_from{Stage::HOME};

   PracticeHistory m_history;
   PracticeSession m_session; // uses m_history
   std::string m_exercise_name;
   DetectionChannel m_channel;
   AudioProcessor m_audio_processor; // uses m_channel
   Clock::time_point m_last_history_save;

   PieceImporter m_importer;

   AudioSetup m_audio_setup;
   HomeScreen m_home_screen;
   StaffSetup m_staff_setup;
   PracticeScreen m_practice_screen; // uses m_session
   SummaryScreen m_summary_screen;
   TunerScreen m_tuner_screen;
   ProgressScreen m_progress_screen;
};
