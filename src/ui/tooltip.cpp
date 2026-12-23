#include "tooltip.hpp"

#include "ui/canvas.hpp"
#include "ui/shapes.hpp"
#include "ui/text.hpp"
#include "ui/theme.hpp"

#include <algorithm>

namespace ui
{

void drawTooltip(sf::RenderTarget& target, sf::Vector2f position, std::string_view text)
{
   constexpr float PADDING = 14.f;

   Label label{text, 15.f, &theme::Theme::text_primary};
   const float width = label.width() + (2.f * PADDING);
   position.x = std::min(position.x, CANVAS_SIZE.x - CANVAS_MARGIN - width);
   const theme::ButtonColors& colors = theme::current().standard.hovered;
   drawRoundedRect(target, {position, {width, TOOLTIP_HEIGHT}}, colors.fill, colors.outline);
   label.placeLeftMiddle(position.x + PADDING, position.y + (TOOLTIP_HEIGHT / 2.f));
   target.draw(label);
}

} // namespace ui
