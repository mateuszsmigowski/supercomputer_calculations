#ifndef VISUALIZER_H
#define VISUALIZER_H

#include <SFML/Graphics.hpp>
#include "grid.h"
#include <cstdint>

// Forward-declare Macroscopic struct as we only use it by reference
struct Macroscopic;

class Visualizer {
public:
    Visualizer(unsigned int width, unsigned int height, const std::string& title);

    void update(const Grid<Macroscopic>& macro_vars, const Grid<bool>& obstacle);
    bool isOpen() const;
    void pollEvents();
    void display();

private:
    sf::RenderWindow window;
    sf::Image image;
    sf::Texture texture;
    sf::Sprite sprite;
    std::vector<std::uint8_t> pixels;
    unsigned int width, height;
};

#endif // VISUALIZER_H
