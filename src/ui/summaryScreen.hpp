#pragma once

#include "game/sessionSummary.hpp"
#include "ui/interactive.hpp"
#include "ui/text.hpp"
#include "ui/widgets.hpp"

#include <SFML/Graphics.hpp>

#include <functional>
#include <string>
#include <string_view>
#include <vector>

// Shows how a session went: a heatmap of the fretboard for notes, and the
// slowest notes or chords.
class SummaryScreen : public Interactive
{
public:
   SummaryScreen(std::function<void()> play_again, std::function<void()> change_setup);

   // The remark is added to the subtitle. The unit is what one answer is: a
   // "note", a "chord" or an "interval". Only notes get a heatmap.
   void show(
      const std::string& title,
      const std::string& remark,
      SessionSummary summary,
      std::string_view unit);

   void mouseMoved(sf::Vector2f pos) override;
   void mouseDown(sf::Vector2f pos) override;
   void mouseUp(sf::Vector2f pos) override;
   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
   SessionSummary m_summary;
   bool m_chords{false};
   ui::Label m_title;
   ui::Label m_subtitle;
   ui::Label m_list_title;
   ui::Label m_diagram_title;
   std::vector<ui::Label> m_list;
   Button m_setup_button;
   Button m_again_button;
};
