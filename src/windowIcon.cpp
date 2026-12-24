#include "windowIcon.hpp"

#include "music/glyphs.hpp"
#include "ui/font.hpp"
#include "ui/shapes.hpp"

#include <SFML/Graphics.hpp>

#include <algorithm>

namespace
{

constexpr unsigned ICON_SIZE = 128;
constexpr float ICON_CORNER_RADIUS = 26.f;
// How much of the icon's height the clef takes up.
constexpr float ICON_CLEF_HEIGHT = 0.86f;
constexpr sf::Color ICON_BACKGROUND{30, 24, 20};
constexpr sf::Color ICON_CLEF{226, 212, 190};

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

} // namespace

sf::Image makeWindowIcon(const sf::ContextSettings& settings)
{
   const float size = static_cast<float>(ICON_SIZE);
   const sf::Vector2f middle{size / 2.f, size / 2.f};
   sf::RenderTexture canvas{{ICON_SIZE, ICON_SIZE}, settings};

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
