#include "app.hpp"

#include "platform/appPaths.hpp"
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

using Clock = std::chrono::steady_clock;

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
   : m_window{sf::VideoMode({1, 1}), "Staff flashcard", sf::Style::Titlebar | sf::Style::Close}
   , m_session{std::random_device{}()}
   , m_audio_processor{m_channel}
   , m_audio_setup{[this](const std::string& device) { pickDevice(device); }}
   , m_staff_setup{
        loadSelection(),
        {
           .start = [this](Exercise exercise) { startExercise(std::move(exercise)); },
           .back = [this] { showAudioSetup(); },
           .selection_changed = saveSelection,
        }}
{
   m_window.setFramerateLimit(FRAMERATE_LIMIT);
   if (selectSavedDevice())
   {
      showPracticeSetup();
   }
   else
   {
      showAudioSetup();
   }
}

void App::run()
{
   while (m_window.isOpen())
   {
      pollEvents();
      if (m_stage == Stage::RUNNING)
      {
         updateSession();
      }
      draw();
   }
}

void App::pollEvents()
{
   while (const std::optional<sf::Event> event = m_window.pollEvent())
   {
      Interactive* screen = currentScreen();
      if (event->is<sf::Event::Closed>())
      {
         m_window.close();
      }
      else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
      {
         handleKeyPressed(*key);
      }
      else if (screen == nullptr)
      {
         continue;
      }
      else if (const auto* moved = event->getIf<sf::Event::MouseMoved>())
      {
         screen->mouseMoved(m_window.mapPixelToCoords(moved->position));
      }
      else if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>();
               pressed != nullptr and pressed->button == sf::Mouse::Button::Left)
      {
         screen->mouseDown(m_window.mapPixelToCoords(pressed->position));
      }
      else if (const auto* released = event->getIf<sf::Event::MouseButtonReleased>();
               released != nullptr and released->button == sf::Mouse::Button::Left)
      {
         screen->mouseUp(m_window.mapPixelToCoords(released->position));
      }
   }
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
      break;
   case sf::Keyboard::Key::Backspace:
      if (m_stage == Stage::RUNNING)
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
   m_window.clear(theme::BACKGROUND);
   if (const Interactive* screen = currentScreen())
   {
      m_window.draw(*screen);
   }
   else
   {
      m_staff_view.draw(m_window, m_session, Clock::now());
   }
   m_window.display();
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
      setViewSize(m_audio_setup.size());
      return;
   }
   saveFile(DEVICE_FILE, [&](std::ostream& out) { out << device; });
   showPracticeSetup();
}

void App::showAudioSetup()
{
   m_audio_processor.stop();
   m_audio_setup.setDevices(AudioProcessor::getAvailableDevices());
   setViewSize(m_audio_setup.size());
   m_stage = Stage::AUDIO_SETUP;
}

void App::showPracticeSetup()
{
   m_audio_processor.stop();
   setViewSize(StaffSetup::size());
   m_stage = Stage::PRACTICE_SETUP;
}

void App::startExercise(Exercise exercise)
{
   m_session.start(std::move(exercise), Clock::now());
   publishTarget();
   if (not m_audio_processor.start(NoteDetector::SAMPLE_RATE))
   {
      showAudioSetup();
      m_audio_setup.showError("Could not record from that input. Please choose another.");
      setViewSize(m_audio_setup.size());
      return;
   }
   setViewSize(StaffView::sizeFor(m_session.exercise()));
   m_stage = Stage::RUNNING;
}

void App::updateSession()
{
   for (const std::vector<NoteOctave>& detected : m_channel.takeDetections())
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

void App::setViewSize(sf::Vector2f size)
{
   m_window.setSize(sf::Vector2u{size});
   m_window.setView(sf::View{sf::FloatRect{{0.f, 0.f}, size}});
}

Interactive* App::currentScreen()
{
   switch (m_stage)
   {
   case Stage::AUDIO_SETUP: return &m_audio_setup;
   case Stage::PRACTICE_SETUP: return &m_staff_setup;
   case Stage::RUNNING: return nullptr;
   }
   std::unreachable();
}
