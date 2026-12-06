#include "app/Game.hpp"

#include <SFML/Graphics.hpp>
#include <optional>
#include <utility>

int main() {
    sf::RenderWindow window(sf::VideoMode({1200, 800}), "Tetris");
    sf::Texture tetrisBlocks;
    if (!tetrisBlocks.loadFromFile("assets/img/tetrisBlocks.png")) {
        return -1;
    }
    sf::Texture settingsGear;
    if (!settingsGear.loadFromFile("assets/img/settingsGear.png")) {
        return -1;
    }
    sf::Texture dropDownIcon;
    if (!dropDownIcon.loadFromFile("assets/img/dropDownIcon.png")) {
        return -1;
    }

    Game game(std::move(tetrisBlocks), std::move(settingsGear), std::move(dropDownIcon));
    window.setFramerateLimit(game.frameRate);

    sf::Clock fpsClock;
    while (window.isOpen()) {
        sf::Time frameTime = fpsClock.restart();
        float frameLength = 1.0f / frameTime.asSeconds();
        game.recordFrameTime(frameLength);

        while (const std::optional event = window.pollEvent()) {
            game.handleWindowEvent(window, *event);
        }

        sf::Vector2i mousePosition = sf::Mouse::getPosition(window);
        game.processMousePosition(window.mapPixelToCoords(mousePosition));
        game.processGameplayInputBuffer();
        window.clear(sf::Color(30, 30, 30));
        game.update(frameLength);
        game.applySettings(window);
        game.draw(window);
        window.display();
    }

    return 0;
}
