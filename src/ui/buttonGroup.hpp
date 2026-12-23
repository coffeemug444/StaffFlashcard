#pragma once

#include "ui/widgets.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// A grid of toggle buttons that belong to one choice, either single-choice
// (radio) or multi-select.
class ButtonGroup : public Interactive
{
public:
   enum class Choice : std::uint8_t
   {
      SINGLE,
      MULTIPLE
   };

   struct Layout
   {
      float center_x; // every row is centered on this
      float top;
      sf::Vector2f button_size;
      float gap;
      std::size_t columns;
   };

   ButtonGroup(const std::vector<std::string>& labels, const Layout& layout, Choice choice);

   std::size_t size() const { return m_buttons.size(); }

   std::optional<std::size_t> selected() const;
   // The colour of a button's text as it looks now, for what is drawn over it.
   sf::Color textColor(std::size_t index) const { return m_buttons.at(index).textColor(); }
   void select(std::optional<std::size_t> index);

   // A group may have fewer buttons than flags: the flags without a button
   // are not set.
   template <std::size_t N>
   std::array<bool, N> flags() const
   {
      std::array<bool, N> out{};
      for (std::size_t i = 0; i < std::min(N, m_buttons.size()); ++i)
      {
         out.at(i) = m_buttons.at(i).checked();
      }
      return out;
   }

   template <std::size_t N>
   void setFlags(const std::array<bool, N>& flags)
   {
      for (std::size_t i = 0; i < std::min(N, m_buttons.size()); ++i)
      {
         m_buttons.at(i).setChecked(flags.at(i));
      }
   }

   void setEnabled(std::size_t index, bool enabled);

   void mouseMoved(sf::Vector2f pos) override;
   void mouseDown(sf::Vector2f pos) override;
   void mouseUp(sf::Vector2f pos) override;
   void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
   std::vector<ToggleButton> m_buttons;
   Choice m_choice;
};
