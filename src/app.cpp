#include "app.hpp"

#include "platform/appPaths.hpp"
#include "game/progress.hpp"
#include "music/glyphs.hpp"
#include "music/musicXml.hpp"
#include "ui/canvas.hpp"
#include "ui/font.hpp"
#include "ui/shapes.hpp"
#include "ui/theme.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <expected>
#include <filesystem>
#include <system_error>
#include <ctime>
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
constexpr std::string_view PIECE_DIRECTORY = "pieces";
constexpr std::array<std::string_view, 2> PIECE_EXTENSIONS = {".musicxml", ".xml"};
constexpr std::uintmax_t MAX_PIECE_BYTES = 32u * 1024u * 1024u;
constexpr int MIN_ANSWERS_FOR_SUMMARY = 5;
constexpr sf::Vector2u MINIMUM_WINDOW_SIZE{480, 320};
constexpr unsigned ANTI_ALIASING = 4;
constexpr std::chrono::duration<float> TRANSITION_TIME{0.15f};
constexpr std::chrono::seconds HISTORY_SAVE_INTERVAL{30};
constexpr const char* WINDOW_TITLE = "Staff flashcard";
constexpr int MAX_WINDOW_COORDINATE = 16384;
constexpr unsigned ICON_SIZE = 128;
constexpr float ICON_CORNER_RADIUS = 26.f;
// How much of the icon's height the clef takes up.
constexpr float ICON_CLEF_HEIGHT = 0.86f;
constexpr sf::Color ICON_BACKGROUND{30, 24, 20};
constexpr sf::Color ICON_CLEF{226, 212, 190};

constexpr float SCROLL_ROWS_PER_NOTCH = 1.f;

// Writes a new file and then puts it in the place of the old one, so that a
// crash while writing cannot damage what was saved before. Failing to save is
// not worth interrupting practice for.
template <typename Write>
void saveFile(std::string_view name, Write write)
{
   const std::filesystem::path path = appFile(name);
   std::filesystem::path temporary = path;
   temporary += ".tmp";
   {
      std::ofstream file{temporary};
      write(file);
      file.flush();
      if (not file)
      {
         std::cerr << "Could not write " << temporary.string() << '\n';
         return;
      }
   }
   std::error_code error;
   std::filesystem::rename(temporary, path, error);
   if (error)
   {
      std::cerr << "Could not replace " << path.string() << ": " << error.message() << '\n';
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

// The local date as YYYY-MM-DD.
std::string today()
{
   const std::time_t now = std::time(nullptr);
   std::array<char, 16> text{};
   std::strftime(text.data(), text.size(), "%Y-%m-%d", std::localtime(&now));
   return text.data();
}

// What one answer of the exercise is called.
std::string unitOf(const Exercise& exercise)
{
   const auto* chords = std::get_if<ChordPractice>(&exercise);
   return chords != nullptr ? chords->unit : "note";
}

sf::ContextSettings contextSettings()
{
   return sf::ContextSettings{.antiAliasingLevel = ANTI_ALIASING};
}

// Where the drawn pixels of an image are.
sf::FloatRect inkBounds(const sf::Image& image)
{
   const sf::Vector2u size = image.getSize();
   sf::Vector2u low = size;
   sf::Vector2u high{0, 0};
   for (unsigned y = 0; y < size.y; ++y)
   {
      for (unsigned x = 0; x < size.x; ++x)
      {
         if (image.getPixel({x, y}).a > 0)
         {
            low = {std::min(low.x, x), std::min(low.y, y)};
            high = {std::max(high.x, x + 1), std::max(high.y, y + 1)};
         }
      }
   }
   return {sf::Vector2f{low}, sf::Vector2f{high} - sf::Vector2f{low}};
}

// A treble clef on a rounded tile, in the colours of the dark theme whichever
// theme is chosen, so that it is the same icon every time.
sf::Image windowIcon()
{
   const float size = static_cast<float>(ICON_SIZE);
   const sf::Vector2f middle{size / 2.f, size / 2.f};
   sf::RenderTexture canvas{{ICON_SIZE, ICON_SIZE}, contextSettings()};

   sf::Text clef{ui::font(), sf::String{glyphs::CLEF}, ICON_SIZE};
   clef.setFillColor(ICON_CLEF);
   const sf::FloatRect bounds = clef.getLocalBounds();
   const float scale = size * ICON_CLEF_HEIGHT / bounds.size.y;
   clef.setOrigin(bounds.getCenter());
   clef.setScale({scale, scale});
   clef.setPosition(middle);

   // The bounds of the text are not those of what is drawn, so the clef is
   // drawn once to see where it ends up, and then moved to the middle.
   canvas.clear(sf::Color::Transparent);
   canvas.draw(clef);
   canvas.display();
   clef.move(middle - inkBounds(canvas.getTexture().copyToImage()).getCenter());

   canvas.clear(sf::Color::Transparent);
   ui::drawRoundedRect(
      canvas, {{0.f, 0.f}, {size, size}}, ICON_BACKGROUND, ICON_BACKGROUND,
      ICON_CORNER_RADIUS);
   canvas.draw(clef);
   canvas.display();
   return canvas.getTexture().copyToImage();
}

// The size of the window, or of the screen if it is fullscreen.
sf::VideoMode videoModeFor(const Settings& settings)
{
   const sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
   if (settings.fullscreen)
   {
      return desktop;
   }
   if (not settings.window.has_value())
   {
      return sf::VideoMode{sf::Vector2u{ui::CANVAS_SIZE}};
   }
   return sf::VideoMode{{
      std::clamp(settings.window->width, MINIMUM_WINDOW_SIZE.x,
                 std::max(desktop.size.x, MINIMUM_WINDOW_SIZE.x)),
      std::clamp(settings.window->height, MINIMUM_WINDOW_SIZE.y,
                 std::max(desktop.size.y, MINIMUM_WINDOW_SIZE.y)),
   }};
}

sf::State stateFor(const Settings& settings)
{
   return settings.fullscreen ? sf::State::Fullscreen : sf::State::Windowed;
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

// The MusicXML files in the pieces folder, which is created if it is missing.
std::vector<std::string> listPieces()
{
   const std::filesystem::path directory = appFile(PIECE_DIRECTORY);
   std::error_code error;
   std::filesystem::create_directories(directory, error);

   std::vector<std::string> files;
   for (std::filesystem::directory_iterator it{directory, error};
        not error and it != std::filesystem::directory_iterator{};
        it.increment(error))
   {
      std::string extension = it->path().extension().string();
      std::ranges::transform(extension, extension.begin(), [](unsigned char c) {
         return static_cast<char>(std::tolower(c));
      });
      if (it->is_regular_file(error)
          and std::ranges::contains(PIECE_EXTENSIONS, extension))
      {
         files.push_back(it->path().filename().string());
      }
   }
   std::ranges::sort(files);
   return files;
}

std::expected<Piece, std::string> loadPiece(const std::string& file_name)
{
   const std::filesystem::path path = appFile(PIECE_DIRECTORY) / file_name;
   std::error_code error;
   const std::uintmax_t size = std::filesystem::file_size(path, error);
   std::ifstream file{path, std::ios::binary};
   if (error or not file)
   {
      return std::unexpected{"Could not open " + file_name + "."};
   }
   if (size > MAX_PIECE_BYTES)
   {
      return std::unexpected{file_name + " is too large to be one piece."};
   }
   std::string text(static_cast<std::size_t>(size), '\0');
   file.read(text.data(), static_cast<std::streamsize>(text.size()));
   text.resize(static_cast<std::size_t>(file.gcount()));

   std::expected<Piece, std::string> piece = readMusicXml(text);
   // The name in the list, which can be changed there, and not what the file
   // calls itself.
   if (piece.has_value())
   {
      piece->title = path.stem().string();
   }
   return piece;
}

std::optional<std::string> deletePiece(const std::string& file_name)
{
   std::error_code error;
   if (not std::filesystem::remove(appFile(PIECE_DIRECTORY) / file_name, error) or error)
   {
      return "Could not delete " + file_name + ".";
   }
   return std::nullopt;
}

std::expected<std::string, std::string> renamePiece(
   const std::string& file_name, const std::string& name)
{
   const std::filesystem::path directory = appFile(PIECE_DIRECTORY);
   const std::string renamed = name + std::filesystem::path{file_name}.extension().string();
   // A name is a name in the pieces folder, and nothing else.
   if (name.empty() or name.front() == '.'
       or std::filesystem::path{renamed}.filename().string() != renamed)
   {
      return std::unexpected{"That name cannot be used for a file."};
   }
   std::error_code error;
   if (std::filesystem::exists(directory / renamed, error))
   {
      return std::unexpected{"There is a piece with that name already."};
   }
   std::filesystem::rename(directory / file_name, directory / renamed, error);
   if (error)
   {
      return std::unexpected{"Could not rename " + file_name + "."};
   }
   return renamed;
}

void saveSelection(const PracticeSelection& selection)
{
   saveFile(SELECTION_FILE, [&](std::ostream& out) { writeSelection(out, selection); });
}

} // namespace

App::App()
   : m_settings{loadSettings()}
   , m_window{
        videoModeFor(m_settings),
        WINDOW_TITLE,
        sf::Style::Default,
        stateFor(m_settings),
        contextSettings()}
   , m_history{loadHistory()}
   , m_session{std::random_device{}(), m_history}
   , m_audio_processor{m_channel}
   , m_audio_setup{
        [this](const std::string& device) { pickDevice(device); },
        [this] { showHome(); }}
   , m_home_screen{
        m_settings.advanced,
        {
           .open_section = [this](PracticeSection section) { openSection(section); },
           .open_tuner = [this] { showTuner(); },
           .open_progress = [this] { showProgress(); },
           .open_audio_setup = [this] { showAudioSetup(); },
           .toggle_theme = [this] { toggleTheme(); },
           .set_advanced =
              [this](bool advanced) {
                 m_settings.advanced = advanced;
                 saveSettings();
                 m_staff_setup.setAdvanced(advanced);
              },
        }}
   , m_staff_setup{
        loadSelection(),
        m_settings.practice,
        m_settings.advanced,
        {
           .start = [this](Exercise exercise, std::string name) {
              startExercise(std::move(exercise), std::move(name));
           },
           .load_piece = loadPiece,
           .delete_piece = deletePiece,
           .rename_piece = renamePiece,
           .import_piece = [this] { m_importer.start(); },
           .back = [this] { showHome(); },
           .selection_changed = saveSelection,
           .options_changed =
              [this](const PracticeOptions& options) {
                 m_settings.practice = options;
                 saveSettings();
              },
        }}
   , m_practice_screen{m_session}
   , m_summary_screen{
        [this] { restartExercise(); }, [this] { showPracticeSetup(); }}
   , m_tuner_screen{[this] { leaveTool(); }}
   , m_progress_screen{[this] { leaveTool(); }}
{
   theme::set(m_settings.theme);
   setUpWindow();

   m_staff_setup.setPieces(listPieces());
   m_audio_setup.setDevices(AudioProcessor::getAvailableDevices());
   if (selectSavedDevice())
   {
      m_stage = Stage::PRACTICE_SETUP;
   }
}

void App::run()
{
   while (m_window.isOpen())
   {
      pollEvents();
      if (not m_window.isOpen())
      {
         break;
      }
      updateImport();
      if (m_stage == Stage::RUNNING)
      {
         updateSession();
         m_practice_screen.update(Clock::now());
         if (Clock::now() - m_last_history_save > HISTORY_SAVE_INTERVAL)
         {
            saveHistory();
         }
      }
      else if (m_stage == Stage::AUDIO_SETUP and m_audio_setup.isListening())
      {
         m_audio_setup.update(m_channel.pitch().level, Clock::now());
      }
      else if (m_stage == Stage::TUNER)
      {
         m_tuner_screen.update(m_channel.pitch(), Clock::now());
      }
      draw();
   }
}

void App::close()
{
   rememberWindow();
   saveSettings();
   saveHistory();
   m_audio_processor.stop();
   m_window.close();
}

void App::setUpWindow()
{
   m_window.setFramerateLimit(FRAMERATE_LIMIT);
   m_window.setMinimumSize(MINIMUM_WINDOW_SIZE);
   static const sf::Image icon = windowIcon();
   m_window.setIcon(icon);
   if (not m_settings.fullscreen and m_settings.window.has_value()
       and std::abs(m_settings.window->x) < MAX_WINDOW_COORDINATE
       and std::abs(m_settings.window->y) < MAX_WINDOW_COORDINATE)
   {
      m_window.setPosition({m_settings.window->x, m_settings.window->y});
   }
}

void App::rememberWindow()
{
   if (m_settings.fullscreen or not m_window.isOpen())
   {
      return;
   }
   const sf::Vector2i position = m_window.getPosition();
   const sf::Vector2u size = m_window.getSize();
   m_settings.window =
      WindowPlacement{.x = position.x, .y = position.y, .width = size.x, .height = size.y};
}

void App::toggleFullscreen()
{
   rememberWindow();
   m_settings.fullscreen = not m_settings.fullscreen;
   m_transition_start.reset(); // the previous frame has the old size
   m_window.create(
      videoModeFor(m_settings),
      WINDOW_TITLE,
      sf::Style::Default,
      stateFor(m_settings),
      contextSettings());
   setUpWindow();
   saveSettings();
}

void App::pollEvents()
{
   // Applied here so that mouse positions match the current window size.
   m_window.setView(ui::canvasView(m_window.getSize()));
   while (const std::optional<sf::Event> event = m_window.pollEvent())
   {
      if (event->is<sf::Event::Closed>())
      {
         close();
         return;
      }
      else if (const auto* resized = event->getIf<sf::Event::Resized>())
      {
         m_window.setView(ui::canvasView(resized->size));
      }
      else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
      {
         handleKeyPressed(*key);
      }
      else if (const auto* text = event->getIf<sf::Event::TextEntered>();
               text != nullptr and m_stage == Stage::PRACTICE_SETUP)
      {
         m_staff_setup.textEntered(text->unicode);
      }
      else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>();
               wheel != nullptr and m_stage == Stage::PRACTICE_SETUP
               and wheel->wheel == sf::Mouse::Wheel::Vertical)
      {
         m_staff_setup.scrollPieces(
            -static_cast<int>(std::round(wheel->delta * SCROLL_ROWS_PER_NOTCH)));
         // The buttons under the mouse are new ones.
         m_staff_setup.mouseMoved(m_window.mapPixelToCoords(wheel->position));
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
   (currentScreen().*handler)(pos);
}

void App::handleKeyPressed(const sf::Event::KeyPressed& event)
{
   // While a piece is renamed, the keys are for its name.
   if (m_stage == Stage::PRACTICE_SETUP and m_staff_setup.isEditing())
   {
      switch (event.code)
      {
      case sf::Keyboard::Key::Enter: m_staff_setup.finishEditing(true); break;
      case sf::Keyboard::Key::Escape: m_staff_setup.finishEditing(false); break;
      case sf::Keyboard::Key::Backspace: m_staff_setup.eraseCharacter(); break;
      default: break;
      }
      return;
   }
   if ((m_stage == Stage::PRACTICE_SETUP or m_stage == Stage::HOME)
       and handleSetupKey(event.code))
   {
      return;
   }
   switch (event.code)
   {
   case sf::Keyboard::Key::Escape:
      close();
      break;
   case sf::Keyboard::Key::F11:
      toggleFullscreen();
      break;
   case sf::Keyboard::Key::L:
      toggleTheme();
      break;
   case sf::Keyboard::Key::Enter:
      if (m_stage == Stage::RUNNING)
      {
         cheat();
      }
      else if (m_stage == Stage::AUDIO_SETUP and m_audio_setup.isListening())
      {
         showHome();
      }
      else if (m_stage == Stage::HOME)
      {
         showPracticeSetup(); // the section that was used last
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
      else if (m_stage == Stage::TUNER or m_stage == Stage::PROGRESS)
      {
         leaveTool();
      }
      else if (m_stage == Stage::PRACTICE_SETUP)
      {
         showHome();
      }
      break;
   default:
      break;
   }
}

bool App::handleSetupKey(sf::Keyboard::Key key)
{
   using Key = sf::Keyboard::Key;
   constexpr std::array NUMBER_KEYS = {Key::Num1, Key::Num2, Key::Num3, Key::Num4, Key::Num5};
   constexpr std::array NUMPAD_KEYS = {
      Key::Numpad1, Key::Numpad2, Key::Numpad3, Key::Numpad4, Key::Numpad5};
   const bool home = m_stage == Stage::HOME;
   for (const auto& keys : {NUMBER_KEYS, NUMPAD_KEYS})
   {
      if (const auto it = std::ranges::find(keys, key); it != keys.end())
      {
         const auto number = static_cast<std::size_t>(it - keys.begin());
         if (not home)
         {
            m_staff_setup.selectTab(number);
         }
         else if (number < PRACTICE_SECTION_COUNT)
         {
            openSection(static_cast<PracticeSection>(number));
         }
         return true;
      }
   }
   switch (key)
   {
   case Key::T: showTuner(); return true;
   case Key::P: showProgress(); return true;
   case Key::F1:
      if (home)
      {
         m_home_screen.toggleKeys();
      }
      return home;
   case Key::Left:
   case Key::Right:
      if (not home)
      {
         m_staff_setup.stepTab(key == Key::Left ? -1 : 1);
      }
      return not home;
   case Key::Up:
   case Key::Down:
      if (not home)
      {
         m_staff_setup.scrollPieces(key == Key::Up ? -1 : 1);
      }
      return not home;
   default: return false;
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
}

void App::beginTransition()
{
   if (m_previous_frame.getSize() != m_window.getSize()
       and not m_previous_frame.resize(m_window.getSize(), contextSettings()))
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
   // The mouse may have moved since the screen was last shown.
   currentScreen().mouseMoved(m_window.mapPixelToCoords(sf::Mouse::getPosition(m_window)));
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

void App::saveHistory()
{
   m_last_history_save = Clock::now();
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
   // This runs in the click of a device button, so the list must stay as it
   // is: showAudioSetup() and listen() would replace it.
   m_audio_processor.stop();
   if (not m_audio_processor.setDevice(device))
   {
      m_audio_setup.showError("Could not open that input. Please choose another.");
      return;
   }
   m_channel.setTuning(true); // the pitch readings carry the input level
   if (not m_audio_processor.start(NoteDetector::SAMPLE_RATE))
   {
      m_audio_setup.showError("Could not record from that input. Please choose another.");
      return;
   }
   saveFile(DEVICE_FILE, [&](std::ostream& out) { out << device; });
   m_audio_setup.setListening(device, Clock::now());
}

void App::showAudioSetup()
{
   m_audio_processor.stop();
   m_audio_setup.setDevices(AudioProcessor::getAvailableDevices());
   switchStage(Stage::AUDIO_SETUP);
}

void App::showHome()
{
   m_audio_processor.stop();
   switchStage(Stage::HOME);
}

void App::openSection(PracticeSection section)
{
   m_staff_setup.showSection(section);
   showPracticeSetup();
}

void App::leaveTool()
{
   if (m_tool_opened_from == Stage::HOME)
   {
      showHome();
   }
   else
   {
      showPracticeSetup();
   }
}

void App::showPracticeSetup()
{
   m_audio_processor.stop();
   m_staff_setup.setPieces(listPieces());
   switchStage(Stage::PRACTICE_SETUP);
}

void App::restartExercise()
{
   startExercise(m_session.exercise(), m_exercise_name);
}

void App::startExercise(Exercise exercise, std::string name)
{
   m_exercise_name = std::move(name);
   m_session.start(std::move(exercise), Clock::now(), m_settings.practice);
   m_last_history_save = Clock::now();
   m_channel.setTuning(false);
   publishTarget();
   if (listen())
   {
      m_practice_screen.reset(Clock::now());
      switchStage(Stage::RUNNING);
   }
}

void App::showTuner()
{
   m_tool_opened_from = m_stage;
   m_channel.setTuning(true);
   if (listen())
   {
      m_tuner_screen.reset(Clock::now());
      switchStage(Stage::TUNER);
   }
}

void App::showProgress()
{
   m_tool_opened_from = m_stage;
   beginTransition(); // before the screen changes
   m_progress_screen.show(summariseProgress(m_history));
   m_stage = Stage::PROGRESS;
}

bool App::listen()
{
   if (m_audio_processor.start(NoteDetector::SAMPLE_RATE))
   {
      return true;
   }
   showAudioSetup();
   m_audio_setup.showError("Could not record from that input. Please choose another.");
   return false;
}

void App::finishExercise()
{
   const bool finished = m_session.phase(Clock::now()) == PracticeSession::Phase::FINISHED;
   const bool sprint_finished = finished and m_session.isSprint();
   const int score = static_cast<int>(m_session.answers().size());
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
   else if (finished)
   {
      title = "Piece finished";
   }
   const bool worth_keeping = finished or score >= MIN_ANSWERS_FOR_SUMMARY;
   const SessionSummary summary = summarise(m_session.answers());
   if (worth_keeping and score > 0)
   {
      m_history.recordSession({
         .date = today(),
         .answers = summary.answers,
         .average_seconds = summary.average_seconds,
         .mistakes = summary.mistakes,
         .exercise = m_exercise_name,
      });
   }
   saveHistory();

   if (not worth_keeping)
   {
      showPracticeSetup();
      return;
   }
   m_audio_processor.stop();
   beginTransition(); // before the summary changes
   m_summary_screen.show(
      title,
      remark,
      summary,
      unitOf(m_session.exercise()));
   m_stage = Stage::SUMMARY;
}

void App::updateImport()
{
   m_staff_setup.setImportProgress(m_importer.progress());
   const std::optional<PieceImporter::Result> result = m_importer.takeResult();
   if (not result.has_value())
   {
      return;
   }
   m_staff_setup.setImportProgress(std::nullopt);
   m_staff_setup.setPieces(listPieces());
   if (not result->message.empty())
   {
      m_staff_setup.showPieceMessage(result->message);
   }
   if (not result->file.empty())
   {
      m_staff_setup.choosePiece(
         result->file,
         result->message.empty() ? "Imported. Compare it with the paper before you rely on it."
                                 : result->message);
   }
}

void App::updateSession()
{
   if (m_session.phase(Clock::now()) == PracticeSession::Phase::FINISHED)
   {
      finishExercise();
      return;
   }
   if (m_channel.takeAttack())
   {
      m_session.handleAttack();
   }
   for (const DetectionChannel::Detection& detection : m_channel.takeDetections())
   {
      if (m_session.handleDetection(detection.notes, Clock::now(), detection.louder))
      {
         publishTarget();
         if (not m_session.follows())
         {
            break; // the remaining detections were for the previous target
         }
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
   if (m_session.follows())
   {
      m_channel.follow();
   }
   else
   {
      m_channel.setTarget(m_session.target());
   }
}

Interactive& App::currentScreen()
{
   switch (m_stage)
   {
   case Stage::AUDIO_SETUP: return m_audio_setup;
   case Stage::HOME: return m_home_screen;
   case Stage::PRACTICE_SETUP: return m_staff_setup;
   case Stage::RUNNING: return m_practice_screen;
   case Stage::SUMMARY: return m_summary_screen;
   case Stage::TUNER: return m_tuner_screen;
   case Stage::PROGRESS: return m_progress_screen;
   }
   std::unreachable();
}
