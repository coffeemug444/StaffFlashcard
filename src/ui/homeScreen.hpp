#pragma once

#include "game/practiceSelection.hpp"
#include "ui/interactive.hpp"
#include "ui/text.hpp"
#include "ui/widgets.hpp"

#include <SFML/Graphics.hpp>

#include <array>
#include <functional>
#include <vector>

// The first screen: leads to the two kinds of practice, and holds the tools
// that do not belong to either.
class HomeScreen : public Interactive
{
public:
   struct Callbacks
   {
      std::function<void(PracticeSection)> open_section;
      std::function<void()> open_tuner;
      std::function<void()> open_progress;
      std::function<void()> open_audio_setup;
      std::function<void()> toggle_theme;
      // Advanced mode was switched on or off.
      std::function<void(bool)> set_advanced;
   };

   HomeScreen(bool advanced, Callbacks callbacks);

   // Shows or hides the list of keys.
   void toggleKeys() { m_show_keys = not m_show_keys; }

   void mouseMoved(sf::Vector2f pos) override;
   void mouseDown(sf::Vector2f pos) override;
   void mouseUp(sf::Vector2f pos) override;
   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
   // A large button with a title and a description on it.
   struct Card
   {
      Button button;
      ui::Label title;
      std::vector<ui::Label> lines;
   };

   void forEachButton(void (Interactive::*handler)(sf::Vector2f), sf::Vector2f pos);

   Callbacks m_callbacks;
   ui::Label m_title;
   ui::Label m_subtitle;
   std::array<Card, PRACTICE_SECTION_COUNT> m_cards; // indexed by PracticeSection
   std::vector<Button> m_tools;
   Checkbox m_advanced;
   std::vector<ui::Label> m_keys;
   bool m_show_keys{false};
};
