#ifndef GAME_HPP
#define GAME_HPP

#include "app/FallingState.hpp"
#include "board/Board.hpp"
#include "guide/Guide.hpp"
#include "input/Actions.hpp"
#include "input/InputQueue.hpp"
#include "input/InputState.hpp"
#include "input/InputThread.hpp"
#include "render/BoardBackground.hpp"
#include "settings/GameSettings.hpp"
#include "settings/SettingsUI.hpp"
#include "utility/CanPlace.hpp"

#include <SFML/Graphics.hpp>
#include <chrono>
#include <set>
#include <vector>

class Game {
public:
    int frameRate = 120;
    int frameRateRefrence = 120;

    Board board;
    FallingState falling;
    GameSettings settings;
    SettingsMenu settingsMenu;
    SettingsMenu openingsMenu;

    std::chrono::milliseconds DAS_DELAY{90};
    int DASint = 90;
    std::chrono::milliseconds ARR_INTERVAL{0};
    int ARRint = 0;

    InputState moveLeftState;
    InputState moveRightState;

    sf::Texture blockTexture;
    sf::Texture settingsGear; 
    sf::Texture dropDownIcon;
    BoardBackground boardBG;
    sf::RectangleShape settingsBtn;
    sf::RectangleShape openingsBtn;

    std::vector<int> releaseTimings;
    std::vector<Guide> guides;
    int activeGuide = 0;
    bool downPressed = false;
    bool displayData = false;
    bool gameOver = false;
    bool showDebug = true;
    int settingsGearAnimationActive = 0; // 0 = not playing, 1 = playing, 2 = played & mouse still over settings

    bool showPossibleMoves = true;
    int timeToCycle = 0;
    int possibleMovePos = 1;
    PieceState originalPieceState;
    std::vector<Position> possibleMoves;

    GameplayInputBuffer gameplayInputBuffer;
    InputThread inputThread;
    std::set<sf::Keyboard::Key> nonGameplayKeysDown;

    std::vector<float> frameTimes;
    float fps = 0.f;
    float maxFrameTime = 0.f;

    explicit Game(sf::Texture tetrisBlocks, sf::Texture settingsGear, sf::Texture dropDownIcon);

    void setupSettingsMenu();
    void setupOpeningsMenu();
    void setupOpenings();
    void handleWindowEvent(sf::RenderWindow& window, const sf::Event& event);
    void processMousePosition(sf::Vector2f mousePosition);
    void processGameplayInputBuffer();
    void update(float frameLength);
    void applySettings(sf::RenderWindow& window);
    void draw(sf::RenderWindow& window);
    void recordFrameTime(float frameLength);

private:
    void handlePressedAction(GameplayAction action, std::chrono::time_point<std::chrono::high_resolution_clock> keyPressTime);
    void handleReleasedAction(GameplayAction action, std::chrono::time_point<std::chrono::high_resolution_clock> keyPressTime);
    void handleNonGameplayAction(NonGameplayAction action, sf::RenderWindow& window);
    void updateFalling(float frameLength);
};

#endif
