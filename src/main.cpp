#include "main.hpp"

#include "bs_assert.hpp"
#include "ui/theme.hpp"

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Keyboard.hpp>

#include <fstream>
#include <functional>
#include <optional>

namespace
{

template <typename... Callable>
struct EventVisitor : Callable...
{
   using Callable::operator()...;
};

template <typename B, typename A>
sf::Vector2<B> convertVec(const sf::Vector2<A>& vec)
{
   return sf::Vector2<B>{
      static_cast<B>(vec.x),
      static_cast<B>(vec.y),
   };
}

constexpr sf::Vector2f RUNNING_SIZE{270.f, 510.f};
constexpr sf::Vector2f FREEPLAY_RUNNING_SIZE{412.f, 510.f};

} // namespace

void Main::pollEvents()
{
   while (const std::optional<sf::Event> event = m_window.pollEvent())
   {
      event->visit(EventVisitor{
         std::bind_front(&Main::handleClosed, this),
         std::bind_front(&Main::handleKeyPressed, this),
         std::bind_front(&Main::handleMouseMoved, this),
         std::bind_front(&Main::handleMouseButtonPressed, this),
         std::bind_front(&Main::handleMouseButtonReleased, this),
         [](auto) {}, // default for unhandled event types
      });
   }
}

void Main::handleClosed(const sf::Event::Closed& /*event*/)
{
   m_window.close();
}

void Main::handleKeyPressed(const sf::Event::KeyPressed& event)
{
   switch (event.code)
   {
   case sf::Keyboard::Key::Escape:
      m_window.close();
      break;
   case sf::Keyboard::Key::Enter:
      if (m_stage == Stage::RUNNING)
      {
         m_staff.cheat();
      }
      else if (m_stage == Stage::NOTES_SETUP)
      {
         m_staff_setup.activate();
      }
      break;
   case sf::Keyboard::Key::Backspace:
      if (m_stage == Stage::RUNNING)
      {
         gotoNotesSetup();
      }
      else if (m_stage == Stage::NOTES_SETUP)
      {
         gotoAudioSetup();
      }
      break;
   default:
      break;
   }
}

void Main::handleMouseMoved(const sf::Event::MouseMoved& event)
{
   const sf::Vector2f pos = convertVec<float>(event.position);
   switch (m_stage)
   {
   using enum Stage;
   case AUDIO_SETUP:
      m_audio_setup.mouseMoved(pos);
      break;
   case NOTES_SETUP:
      m_staff_setup.mouseMoved(pos);
      break;
   case RUNNING:
      break;
   }
}

void Main::handleMouseButtonPressed(const sf::Event::MouseButtonPressed& event)
{
   if (event.button != sf::Mouse::Button::Left)
   {
      return;
   }
   const sf::Vector2f pos = convertVec<float>(event.position);
   switch (m_stage)
   {
   using enum Stage;
   case AUDIO_SETUP:
      m_audio_setup.mouseDown(pos);
      break;
   case NOTES_SETUP:
      m_staff_setup.mouseDown(pos);
      break;
   case RUNNING:
      break;
   }
}

void Main::handleMouseButtonReleased(const sf::Event::MouseButtonReleased& event)
{
   if (event.button != sf::Mouse::Button::Left)
   {
      return;
   }

   const sf::Vector2f pos = convertVec<float>(event.position);
   switch (m_stage)
   {
   using enum Stage;
   case AUDIO_SETUP:
      m_audio_setup.mouseUp(pos);
      break;
   case NOTES_SETUP:
      m_staff_setup.mouseUp(pos);
      break;
   case RUNNING:
      break;
   }
}

void Main::pickAudioDevice(const std::string& device_name)
{
   const bool device_selected = m_audio_processor.setDevice(device_name);
   bs_assert(device_selected);
   if (not device_selected)
   {
      return;
   }

   std::ofstream file("saved_device.dat");
   bs_assert(file.good());
   if (file)
   {
      file << device_name;
   }

   gotoNotesSetup();
}

void Main::gotoAudioSetup()
{
   m_audio_processor.stop();
   m_stage = Stage::AUDIO_SETUP;
   m_audio_setup.setupButtons();
}

void Main::gotoNotesSetup()
{
   m_audio_processor.stop();
   setWindowSize(m_staff_setup.currentSize());
   m_stage = Stage::NOTES_SETUP;
}

void Main::gotoRunning(const std::vector<NoteSet>& notes)
{
   const bool freeplay = not notes.empty() and notes.front().freeplay;
   const sf::Vector2f running_size = freeplay ? FREEPLAY_RUNNING_SIZE : RUNNING_SIZE;
   setWindowSize(running_size);
   const bool started = m_audio_processor.start();
   bs_assert(started);
   if (not started)
   {
      return;
   }
   m_staff.setViewSize(running_size);
   m_staff.setNotes(notes);
   m_stage = Stage::RUNNING;
}

void Main::setWindowSize(const sf::Vector2f& size)
{
   m_window.setSize(convertVec<unsigned>(size));
   m_window.setView(sf::View{sf::FloatRect{{0.f, 0.f}, size}});
}

Main::Main()
   : m_window{sf::VideoMode({1, 1}), "Staff flashcard", sf::Style::Titlebar | sf::Style::Close}
   , m_staff{RUNNING_SIZE, 200.f}
   , m_staff_setup{
        std::bind_front(&Main::gotoRunning, this),
        std::bind_front(&Main::gotoAudioSetup, this),
        std::bind_front(&Main::setWindowSize, this)}
   , m_audio_processor{
        std::bind_front(&Staff::queueDetection, &m_staff),
        std::bind_front(&Staff::targetNotes, &m_staff)}
   , m_stage{Stage::AUDIO_SETUP}
   , m_audio_setup{
        std::bind_front(&Main::pickAudioDevice, this),
        std::bind_front(&Main::setWindowSize, this)}
{
   m_window.setFramerateLimit(144);
}

void Main::loop()
{
   while (m_window.isOpen())
   {
      pollEvents();

      m_window.clear(theme::BACKGROUND);
      switch (m_stage)
      {
      case Stage::AUDIO_SETUP:
         m_window.draw(m_audio_setup);
         break;
      case Stage::NOTES_SETUP:
         m_window.draw(m_staff_setup);
         break;
      case Stage::RUNNING:
         m_staff.update();
         m_window.draw(m_staff);
         break;
      }
      m_window.display();
   }
}

int main()
{
   Main main;
   main.loop();
   return 0;
}
