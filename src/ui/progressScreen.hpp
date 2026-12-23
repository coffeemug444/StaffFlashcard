#pragma once

#include "game/progress.hpp"
#include "ui/interactive.hpp"
#include "ui/text.hpp"
#include "ui/widgets.hpp"

#include <SFML/Graphics.hpp>

#include <functional>
#include <vector>

// Shows what all the practice so far says: how quickly each note on the
// fretboard is found, which notes and chords take longest, and whether the
// answers are getting quicker from day to day.
class ProgressScreen : public Interactive
{
public:
   explicit ProgressScreen(std::function<void()> back);

   void show(Progress progress);

   void mouseMoved(sf::Vector2f pos) override;
   void mouseDown(sf::Vector2f pos) override;
   void mouseUp(sf::Vector2f pos) override;
   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
   void drawTrend(sf::RenderTarget& target) const;

   Progress m_progress;
   ui::Label m_title;
   ui::Label m_subtitle;
   ui::Label m_heatmap_title;
   ui::Label m_heatmap_note;
   ui::Label m_slowest_title;
   ui::Label m_trend_title;
   ui::Label m_trend_note;
   std::vector<ui::Label> m_slowest;
   Button m_back_button;
};
