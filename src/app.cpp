#include "app.hpp"

#include "platform/appPaths.hpp"
#include "ui/canvas.hpp"
#include "ui/shapes.hpp"
#include "ui/text.hpp"
#include "ui/theme.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <optional>
#include <random>
#include <utility>

namespace
{

constexpr std::string_view DEVICE_FILE = "saved_device.dat";
constexpr std::string_view SELECTION_FILE = "saved_selection.dat";
constexpr unsigned FRAMERATE_LIMIT = 144;

constexpr std::string_view SETTINGS_FILE = "settings.dat";
constexpr std::string_view HISTORY_FILE = "practice_history.dat";
constexpr int MIN_ANSWERS_FOR_SUMMARY = 5;
constexpr sf::Vector2u MINIMUM_WINDOW_SIZE{480, 320};
constexpr unsigned ANTI_ALIASING = 4;
constexpr std::chrono::duration<float> TRANSITION_TIME{0.15f};

// Next to the start button of the setup and summary screens.
constexpr sf::Vector2f HOLD_RING_CENTER{696.f, 585.f};
constexpr float HOLD_RING_RADIUS = 13.f;
constexpr float HOLD_RING_THICKNESS = 3.f;
// Hides the ring while a low E is played in passing.
constexpr float MIN_VISIBLE_SKIP_PROGRESS = 0.2f;

constexpr sf::Vector2f THEME_BUTTON_SIZE{96.f, 34.f};
constexpr sf::Vector2f THEME_BUTTON_POSITION{
   ui::CANVAS_SIZE.x - ui::CANVAS_MARGIN - THEME_BUTTON_SIZE.x, 30.f};

// Failing to save is not worth interrupting practice for.
template <typename Write>
void saveFile(std::string_view name, Write write)
{
   std::ofstream file{appFile(name)};
   write(file);
   file.flush();
   if (not file)
   {
      std::cerr << "Could not write " << appFile(name).string() << '\n';
   }
}

// Creates an empty file if there is none yet.
std::ifstream openSavedFile(std::string_view name)
{
   if (not std::filesystem::exists(appFile(name)))
   {
      saveFile(name, [](std::ostream&) {});
   }
   return std::ifstream{appFile(name)};
}

Settings loadSettings()
{
   std::ifstream file = openSavedFile(SETTINGS_FILE);
   return readSettings(file);
}

PracticeHistory loadHistory()
{
   std::ifstream file = openSavedFile(HISTORY_FILE);
   PracticeHistory history;
   history.read(file);
   return history;
}

PracticeSelection loadSelection()
{
   std::ifstream file = openSavedFile(SELECTION_FILE);
   return readSelection(file);
}

void saveSelection(const PracticeSelection& selection)
{
   saveFile(SELECTION_FILE, [&](std::ostream& out) { writeSelection(out, selection); });
}

} // namespace

App::App()
   : m_settings{loadSettings()}
   , m_window{
        sf::VideoMode{sf::Vector2u{ui::CANVAS_SIZE}},
        "Staff flashcard",
        sf::Style::Default,
        sf::State::Windowed,
        sf::ContextSettings{.antiAliasingLevel = ANTI_ALIASING}}
   , m_theme_button{"Theme", [this] { toggleTheme(); }, THEME_BUTTON_SIZE}
   , m_history{loadHistory()}
   , m_session{std::random_device{}(), m_history}
   , m_audio_processor{m_channel}
   , m_audio_setup{[this](const std::string& device) { pickDevice(device); }}
   , m_staff_setup{
        loadSelection(),
        m_settings.practice,
        {
           .start = [this](Exercise exercise, std::string name) {
              startExercise(std::move(exercise), std::move(name));
           },
           .back = [this] { showAudioSetup(); },
           .selection_changed = saveSelection,
           .options_changed =
              [this](const PracticeOptions& options) {
                 m_settings.practice = options;
                 saveSettings();
              },
        }}
   , m_practice_screen{
        m_session,
        m_settings.effects,
        [this](const EffectSettings& effects) {
           m_settings.effects = effects;
           saveSettings();
        }}
   , m_summary_screen{
        [this] { restartExercise(); }, [this] { showPracticeSetup(); }}
{
   theme::set(m_settings.theme);
   m_window.setFramerateLimit(FRAMERATE_LIMIT);
   m_window.setMinimumSize(MINIMUM_WINDOW_SIZE);
   m_theme_button.setPosition(THEME_BUTTON_POSITION);

   m_audio_setup.setDevices(AudioProcessor::getAvailableDevices());
   if (selectSavedDevice() and listen())
   {
      m_stage = Stage::PRACTICE_SETUP;
   }
}

void App::run()
{
   while (m_window.isOpen())
   {
      pollEvents();
      updateHoldGesture();
      if (m_stage == Stage::RUNNING)
      {
         updateSession();
         m_practice_screen.update(m_channel.latest(), Clock::now());
      }
      draw();
   }
   saveHistory();
}

void App::pollEvents()
{
   // Applied here so that mouse positions match the current window size.
   m_window.setView(ui::canvasView(m_window.getSize()));
   while (const std::optional<sf::Event> event = m_window.pollEvent())
   {
      if (event->is<sf::Event::Closed>())
      {
         m_window.close();
      }
      else if (const auto* resized = event->getIf<sf::Event::Resized>())
      {
         m_window.setView(ui::canvasView(resized->size));
      }
      else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
      {
         handleKeyPressed(*key);
      }
      else if (const auto* moved = event->getIf<sf::Event::MouseMoved>())
      {
         sendToWidgets(&Interactive::mouseMoved, moved->position);
      }
      else if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>();
               pressed != nullptr and pressed->button == sf::Mouse::Button::Left)
      {
         sendToWidgets(&Interactive::mouseDown, pressed->position);
      }
      else if (const auto* released = event->getIf<sf::Event::MouseButtonReleased>();
               released != nullptr and released->button == sf::Mouse::Button::Left)
      {
         sendToWidgets(&Interactive::mouseUp, released->position);
      }
   }
}

void App::sendToWidgets(void (Interactive::*handler)(sf::Vector2f), sf::Vector2i pixel)
{
   const sf::Vector2f pos = m_window.mapPixelToCoords(pixel);
   (m_theme_button.*handler)(pos);
   (currentScreen().*handler)(pos);
}

void App::handleKeyPressed(const sf::Event::KeyPressed& event)
{
   switch (event.code)
   {
   case sf::Keyboard::Key::Escape:
      m_window.close();
      break;
   case sf::Keyboard::Key::Enter:
      if (m_stage == Stage::RUNNING)
      {
         cheat();
      }
      else if (m_stage == Stage::PRACTICE_SETUP)
      {
         m_staff_setup.activate();
      }
      else if (m_stage == Stage::SUMMARY)
      {
         restartExercise();
      }
      break;
   case sf::Keyboard::Key::Backspace:
      if (m_stage == Stage::RUNNING)
      {
         finishExercise();
      }
      else if (m_stage == Stage::SUMMARY)
      {
         showPracticeSetup();
      }
      else if (m_stage == Stage::PRACTICE_SETUP)
      {
         showAudioSetup();
      }
      break;
   default:
      break;
   }
}

void App::draw()
{
   drawStage(m_window);
   drawTransition();
   m_window.display();
}

void App::drawStage(sf::RenderTarget& target)
{
   target.clear(theme::current().background);
   target.setView(ui::canvasView(target.getSize()));
   target.draw(currentScreen());
   drawHoldGesture(target);
   target.draw(m_theme_button);
}

void App::drawHoldGesture(sf::RenderTarget& target) const
{
   const float progress = m_hold_gesture.progress();
   const bool running = m_stage == Stage::RUNNING;
   if (not isHoldGestureActive() or (running and progress < MIN_VISIBLE_SKIP_PROGRESS))
   {
      return;
   }
   const theme::Theme& theme = theme::current();
   ui::drawRing(
      target,
      HOLD_RING_CENTER,
      HOLD_RING_RADIUS,
      HOLD_RING_THICKNESS,
      progress,
      theme.glow,
      theme.panel_outline);
   ui::Label label{
      running ? "Skipping" : "Listening: hold the open low E",
      14.f,
      &theme::Theme::text_muted};
   label.placeRightMiddle(HOLD_RING_CENTER.x - HOLD_RING_RADIUS - 10.f, HOLD_RING_CENTER.y);
   target.draw(label);
}

void App::beginTransition()
{
   const sf::ContextSettings settings{.antiAliasingLevel = ANTI_ALIASING};
   if (m_previous_frame.getSize() != m_window.getSize()
       and not m_previous_frame.resize(m_window.getSize(), settings))
   {
      return; // switch without a fade
   }
   drawStage(m_previous_frame);
   m_previous_frame.display();
   m_transition_start = Clock::now();
}

void App::drawTransition()
{
   if (not m_transition_start.has_value())
   {
      return;
   }
   const float progress = (Clock::now() - *m_transition_start) / TRANSITION_TIME;
   if (progress >= 1.f or m_previous_frame.getSize() != m_window.getSize())
   {
      m_transition_start.reset();
      return;
   }
   sf::Sprite previous{m_previous_frame.getTexture()};
   previous.setColor({255, 255, 255, static_cast<std::uint8_t>(255.f * (1.f - progress))});
   m_window.setView(sf::View{sf::FloatRect{{0.f, 0.f}, sf::Vector2f{m_window.getSize()}}});
   m_window.draw(previous);
   m_window.setView(ui::canvasView(m_window.getSize()));
}

void App::switchStage(Stage stage)
{
   beginTransition();
   m_stage = stage;
}

void App::toggleTheme()
{
   beginTransition();
   m_settings.theme =
      m_settings.theme == ThemeName::NIGHT ? ThemeName::PAPER : ThemeName::NIGHT;
   theme::set(m_settings.theme);
   saveSettings();
}

void App::saveSettings() const
{
   saveFile(SETTINGS_FILE, [&](std::ostream& out) { writeSettings(out, m_settings); });
}

void App::saveHistory() const
{
   saveFile(HISTORY_FILE, [&](std::ostream& out) { m_history.write(out); });
}

bool App::selectSavedDevice()
{
   std::string device;
   std::ifstream file = openSavedFile(DEVICE_FILE);
   std::getline(file, device);
   return std::ranges::contains(AudioProcessor::getAvailableDevices(), device)
      and m_audio_processor.setDevice(device);
}

void App::pickDevice(const std::string& device)
{
   if (not m_audio_processor.setDevice(device))
   {
      m_audio_setup.showError("Could not open that input. Please choose another.");
      return;
   }
   saveFile(DEVICE_FILE, [&](std::ostream& out) { out << device; });
   showPracticeSetup();
}

void App::showAudioSetup()
{
   stopListening();
   m_audio_setup.setDevices(AudioProcessor::getAvailableDevices());
   switchStage(Stage::AUDIO_SETUP);
}

void App::showPracticeSetup()
{
   m_channel.setTarget({});
   if (listen())
   {
      switchStage(Stage::PRACTICE_SETUP);
   }
}

void App::restartExercise()
{
   startExercise(m_session.exercise(), m_exercise_name);
}

void App::startExercise(Exercise exercise, std::string name)
{
   m_exercise_name = std::move(name);
   m_session.start(std::move(exercise), Clock::now(), m_settings.practice);
   publishTarget();
   if (listen())
   {
      m_practice_screen.reset(Clock::now());
      switchStage(Stage::RUNNING);
   }
}

bool App::listen()
{
   m_listening = m_listening or m_audio_processor.start(NoteDetector::SAMPLE_RATE);
   if (not m_listening)
   {
      showAudioSetup();
      m_audio_setup.showError("Could not record from that input. Please choose another.");
   }
   return m_listening;
}

void App::stopListening()
{
   m_audio_processor.stop();
   m_listening = false;
}

bool App::isHoldGestureActive() const
{
   switch (m_stage)
   {
   case Stage::AUDIO_SETUP: return false;
   case Stage::PRACTICE_SETUP: return m_staff_setup.canStart();
   case Stage::SUMMARY: return true;
   case Stage::RUNNING:
      return not std::holds_alternative<Freeplay>(m_session.exercise())
         and m_session.phase(Clock::now()) == PracticeSession::Phase::PLAYING
         and not std::ranges::contains(m_session.target(), 0, noteOctaveIndex);
   }
   std::unreachable();
}

void App::updateHoldGesture()
{
   const std::optional<NoteOctave> note = m_channel.latest().lone_note;
   const bool low_e = note.has_value() and noteOctaveIndex(*note) == 0;
   // A completed gesture keeps ringing even if the note is now the target.
   const bool relevant = isHoldGestureActive() or m_hold_gesture.needsRelease();
   if (not m_hold_gesture.update(low_e and relevant, Clock::now()))
   {
      return;
   }
   switch (m_stage)
   {
   case Stage::AUDIO_SETUP: break;
   case Stage::PRACTICE_SETUP: m_staff_setup.activate(); break;
   case Stage::SUMMARY: restartExercise(); break;
   case Stage::RUNNING:
      m_session.skip(Clock::now());
      publishTarget();
      break;
   }
}

void App::finishExercise()
{
   const bool sprint_finished =
      m_session.phase(Clock::now()) == PracticeSession::Phase::FINISHED;
   const int score = m_session.score();
   std::string title = "Session summary";
   std::string remark;
   if (sprint_finished)
   {
      title = "Sprint finished";
      if (m_history.recordScore(m_exercise_name, score))
      {
         remark = "A new best!";
      }
      else if (const std::optional<int> best = m_history.bestScore(m_exercise_name))
      {
         remark = "Your best is " + std::to_string(*best) + ".";
      }
   }
   saveHistory();

   if (not sprint_finished and score < MIN_ANSWERS_FOR_SUMMARY)
   {
      showPracticeSetup();
      return;
   }
   m_channel.setTarget({});
   beginTransition(); // before the summary changes
   m_summary_screen.show(
      title,
      remark,
      summarise(m_session.answers()),
      std::holds_alternative<ChordPractice>(m_session.exercise()));
   m_stage = Stage::SUMMARY;
}

void App::updateSession()
{
   if (m_session.phase(Clock::now()) == PracticeSession::Phase::FINISHED)
   {
      finishExercise();
      return;
   }
   const std::vector<std::vector<NoteOctave>> detections = m_channel.takeDetections();
   if (m_hold_gesture.needsRelease())
   {
      return; // the low E of the gesture is not an answer
   }
   for (const std::vector<NoteOctave>& detected : detections)
   {
      if (m_session.handleDetection(detected, Clock::now()))
      {
         publishTarget();
         break; // the remaining detections were for the previous target
      }
   }
}

void App::cheat()
{
   if (m_session.cheat(Clock::now()))
   {
      publishTarget();
   }
}

void App::publishTarget()
{
   m_channel.setTarget(m_session.target());
}

Interactive& App::currentScreen()
{
   switch (m_stage)
   {
   case Stage::AUDIO_SETUP: return m_audio_setup;
   case Stage::PRACTICE_SETUP: return m_staff_setup;
   case Stage::RUNNING: return m_practice_screen;
   case Stage::SUMMARY: return m_summary_screen;
   }
   std::unreachable();
}
