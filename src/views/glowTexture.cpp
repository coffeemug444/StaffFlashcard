#include "glowTexture.hpp"

#include "views/staffNotation.hpp"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace
{

constexpr sf::Vector2f TEXTURE_SIZE{200.f, 180.f};

// Blurs a row-major image along one axis. Pixels outside it are empty.
std::vector<float> blur(
   const std::vector<float>& pixels,
   sf::Vector2i size,
   sf::Vector2i direction,
   float sigma)
{
   const int radius = static_cast<int>(std::ceil(3.f * sigma));
   std::vector<float> kernel;
   float total = 0.f;
   for (int i = -radius; i <= radius; ++i)
   {
      const float distance = static_cast<float>(i) / sigma;
      kernel.push_back(std::exp(-0.5f * distance * distance));
      total += kernel.back();
   }

   std::vector<float> out(pixels.size(), 0.f);
   for (int y = 0; y < size.y; ++y)
   {
      for (int x = 0; x < size.x; ++x)
      {
         float sum = 0.f;
         for (int i = -radius; i <= radius; ++i)
         {
            const sf::Vector2i source = sf::Vector2i{x, y} + (direction * i);
            if (source.x >= 0 and source.x < size.x and source.y >= 0 and source.y < size.y)
            {
               sum += kernel.at(i + radius) * pixels.at((source.y * size.x) + source.x);
            }
         }
         out.at((y * size.x) + x) = sum / total;
      }
   }
   return out;
}

} // namespace

sf::Texture makeGlowTexture()
{
   struct Layer
   {
      float sigma;
      float strength;
   };
   constexpr std::array<Layer, 3> LAYERS = {{{4.f, 0.45f}, {10.f, 0.5f}, {20.f, 0.6f}}};

   const sf::Vector2u size{TEXTURE_SIZE};
   sf::RenderTexture canvas{size};
   canvas.clear(sf::Color::Transparent);
   sf::Text head = notation::makeNoteHead(sf::Color::White);
   head.setPosition((TEXTURE_SIZE / 2.f) - notation::NOTE_CENTER);
   canvas.draw(head);
   canvas.display();
   const sf::Image note = canvas.getTexture().copyToImage();

   std::vector<float> shape;
   for (unsigned y = 0; y < size.y; ++y)
   {
      for (unsigned x = 0; x < size.x; ++x)
      {
         shape.push_back(static_cast<float>(note.getPixel({x, y}).a) / 255.f);
      }
   }

   std::vector<float> glow(shape.size(), 0.f);
   const sf::Vector2i signed_size{size};
   for (const Layer& layer : LAYERS)
   {
      const std::vector<float> blurred = blur(
         blur(shape, signed_size, {1, 0}, layer.sigma), signed_size, {0, 1}, layer.sigma);
      for (std::size_t i = 0; i < glow.size(); ++i)
      {
         glow.at(i) += layer.strength * blurred.at(i);
      }
   }

   sf::Image image{size, sf::Color::White};
   for (unsigned y = 0; y < size.y; ++y)
   {
      for (unsigned x = 0; x < size.x; ++x)
      {
         const float alpha = std::min(glow.at((y * size.x) + x), 1.f);
         image.setPixel(
            {x, y}, {255, 255, 255, static_cast<std::uint8_t>(std::round(255.f * alpha))});
      }
   }
   sf::Texture texture{image};
   texture.setSmooth(true);
   return texture;
}
