#include "buttonGroup.hpp"

#include <algorithm>

ButtonGroup::ButtonGroup(
   const std::vector<std::string>& labels,
   const Layout& layout,
   Choice choice)
   : m_choice{choice}
{
   m_buttons.reserve(labels.size());
   for (std::size_t i = 0; i < labels.size(); ++i)
   {
      const std::size_t row = i / layout.columns;
      const std::size_t column = i % layout.columns;
      const auto row_count = static_cast<float>(
         std::min(layout.columns, labels.size() - (row * layout.columns)));
      const float row_width =
         (row_count * layout.button_size.x) + ((row_count - 1.f) * layout.gap);

      ToggleButton& button =
         m_buttons.emplace_back(labels.at(i), layout.button_size, choice == Choice::SINGLE);
      button.setPosition({
         layout.center_x - (row_width / 2.f)
            + (static_cast<float>(column) * (layout.button_size.x + layout.gap)),
         layout.top + (static_cast<float>(row) * (layout.button_size.y + layout.gap)),
      });
   }
}

std::optional<std::size_t> ButtonGroup::selected() const
{
   const auto it = std::ranges::find_if(m_buttons, &ToggleButton::checked);
   if (it == m_buttons.end())
   {
      return std::nullopt;
   }
   return static_cast<std::size_t>(it - m_buttons.begin());
}

void ButtonGroup::select(std::optional<std::size_t> index)
{
   for (std::size_t i = 0; i < m_buttons.size(); ++i)
   {
      m_buttons.at(i).setChecked(i == index);
   }
}

void ButtonGroup::setEnabled(std::size_t index, bool enabled)
{
   m_buttons.at(index).setEnabled(enabled);
}

void ButtonGroup::mouseMoved(sf::Vector2f pos)
{
   for (ToggleButton& button : m_buttons)
   {
      button.mouseMoved(pos);
   }
}

void ButtonGroup::mouseDown(sf::Vector2f pos)
{
   for (ToggleButton& button : m_buttons)
   {
      button.mouseDown(pos);
   }
}

void ButtonGroup::mouseUp(sf::Vector2f pos)
{
   std::optional<std::size_t> newly_checked;
   for (std::size_t i = 0; i < m_buttons.size(); ++i)
   {
      ToggleButton& button = m_buttons.at(i);
      const bool was_checked = button.checked();
      button.mouseUp(pos);
      if (button.checked() and not was_checked)
      {
         newly_checked = i;
      }
   }
   if (m_choice == Choice::SINGLE and newly_checked.has_value())
   {
      select(newly_checked);
   }
}

void ButtonGroup::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
   for (const ToggleButton& button : m_buttons)
   {
      target.draw(button, states);
   }
}
