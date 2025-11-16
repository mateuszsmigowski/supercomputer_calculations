#include "include/visualizer.h"
#include "include/lbm.h" // Now include lbm.h here for the full Macroscopic definition
#include <cmath>
#include <algorithm>

Visualizer::Visualizer(unsigned int width, unsigned int height, const std::string& title)
    : window(sf::VideoMode({width, height}), title),
      image({width, height}, sf::Color::Black),
      texture(image),
      sprite(texture),
      width(width),
      height(height) {
    pixels.resize(static_cast<std::size_t>(width) * height * 4); // 4 channels: R, G, B, A
}

bool Visualizer::isOpen() const {
    return window.isOpen();
}

void Visualizer::pollEvents() {

    while (const std::optional event = window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            window.close();
        }
    }
}

void Visualizer::update(const Grid<Macroscopic>& macro_vars, const Grid<bool>& obstacle) {
    for (unsigned int y = 0; y < height; ++y) {
        for (unsigned int x = 0; x < width; ++x) {
            const std::size_t index = (static_cast<std::size_t>(y) * width + x) * 4;

            if (obstacle(x, y)) {
                pixels[index] = 0;     // R
                pixels[index + 1] = 0; // G
                pixels[index + 2] = 0; // B
                pixels[index + 3] = 255; // A
            } else {
                const auto& macro = macro_vars(x, y);
                double velocity_magnitude = std::sqrt(macro.ux * macro.ux + macro.uy * macro.uy);

                // Normalize velocity magnitude to a 0-1 range (adjust max_velocity as needed)
                double max_velocity = 0.05;
                double normalized_velocity = std::min(velocity_magnitude / max_velocity, 1.0);

                // Simple color map: blue (low) -> red (high)
                pixels[index] = static_cast<std::uint8_t>(255.0 * normalized_velocity); // R
                pixels[index + 1] = 0; // G
                pixels[index + 2] = static_cast<std::uint8_t>(255.0 * (1.0 - normalized_velocity)); // B
                pixels[index + 3] = 255;
            }
        }
    }

    texture.update(pixels.data()); // Update the texture from the pixel buffer
}

void Visualizer::display() {
    window.clear();
    window.draw(sprite);
    window.display();
}
