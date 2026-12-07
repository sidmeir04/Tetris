#include "app/Game.hpp"

#include "input/Actions.hpp"
#include "render/BoardRenderer.hpp"
#include "render/DebugOverlay.hpp"
#include "render/Histogram.hpp"
#include "utility/CanPlace.hpp"
#include "guide/GuidePatterns.hpp"

#include <memory>
#include <iostream>
#include <cmath>

Game::Game(sf::Texture tetrisBlocks, sf::Texture settingsGear,  sf::Texture dropDownIcon)
    : board(10, 20),
      moveLeftState(DAS_DELAY, ARR_INTERVAL, -1),
      moveRightState(DAS_DELAY, ARR_INTERVAL, 1),
      blockTexture(std::move(tetrisBlocks)),
      settingsGear(std::move(settingsGear)),
      dropDownIcon(std::move(dropDownIcon)),
      boardBG(createBoardBackground(board.width, board.height, board.tileSize, board.xBuffer, board.yBuffer)),
    inputThread(gameplayInputBuffer, settings.gameplayBindings) {
    settingsBtn.setSize({70, 70});
    settingsBtn.setOrigin({35, 35});
    settingsBtn.setPosition({715, 45});
    settingsBtn.setTexture(&this->settingsGear);
    openingsBtn.setSize({200,70});
    openingsBtn.setOrigin({35,35});
    openingsBtn.setPosition({850,45});
    openingsBtn.setFillColor(sf::Color::Magenta);
    openingsBtn.setOutlineColor(sf::Color::White);
    openingsBtn.setOutlineThickness(2.0f);
    setupSettingsMenu();
    setupOpenings();
    setupOpeningsMenu();
}

void Game::setupSettingsMenu() {
    SettingsPage general;
    general.addElement(std::make_unique<IntInput>(settingsMenu.getFont(), "Frame Rate", sf::Vector2f{150, 100}, frameRate));
    general.addElement(std::make_unique<IntInput>(settingsMenu.getFont(), "DAS", sf::Vector2f{150, 150}, DASint));
    general.addElement(std::make_unique<IntInput>(settingsMenu.getFont(), "ARR", sf::Vector2f{150, 200}, ARRint));
    settingsMenu.addPage(std::move(general));

    SettingsPage gameplayControls;
    float y = 90.f;
    for (auto& binding : settings.gameplayBindings) {
        gameplayControls.addElement(std::make_unique<KeyBinder>(
            settingsMenu.getFont(), binding.action, sf::Vector2f{150, y}, binding));
        y += 45.f;
    }
    settingsMenu.addPage(std::move(gameplayControls));

    SettingsPage menuControls;
    y = 100.f;
    for (auto& binding : settings.nonGameplayBindings) {
        menuControls.addElement(std::make_unique<KeyBinder>(
            settingsMenu.getFont(), binding.action, sf::Vector2f{150, y}, binding));
        y += 50.f;
    }
    settingsMenu.addPage(std::move(menuControls));
}

void Game::setupOpeningsMenu() {
    SettingsPage main;
    float y = 90.0f;
    for(Guide guide : guides) {
        main.addElement(std::make_unique<OpeningTab>(settingsMenu.getFont(), sf::Vector2f{150,y}, &guide, dropDownIcon));
        y += 45.0f;
    }
    openingsMenu.addPage(std::move(main));
}

void Game::setupOpenings() {
    guides.push_back({"New DT Cannon"});
    GuideStep* step1 = new GuideStep(7, nullptr, SDPCguide1);
    GuideStep* step2 = new GuideStep(7, step1, SDPCguide2);
    Guide sdpc("SDPC", step1);
    sdpc.addStep(step2);
    guides.push_back(sdpc);
    board.guide = &guides[0];
}

void Game::handleWindowEvent(sf::RenderWindow& window, const sf::Event& event) {
    if (event.is<sf::Event::Closed>()) {
        window.close();
    }

    if (const auto* resized = event.getIf<sf::Event::Resized>()) {
        sf::FloatRect visibleArea({0.f, 0.f}, sf::Vector2f(resized->size));
        window.setView(sf::View(visibleArea));
    }

    settingsMenu.handleEvent(event);
    openingsMenu.handleEvent(event);

    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>()) {
        if (nonGameplayKeysDown.insert(keyPressed->code).second) {
            for (std::size_t i = 0; i < settings.nonGameplayBindings.size(); ++i) {
                if (keyPressed->code == settings.nonGameplayBindings[i].key) {
                    handleNonGameplayAction(settings.nonGameplayActionAt(i), window);
                }
            }
        }
    }
    if (const auto* keyReleased = event.getIf<sf::Event::KeyReleased>()) {
        nonGameplayKeysDown.erase(keyReleased->code);
    }
    if (event.is<sf::Event::FocusLost>()) {
        nonGameplayKeysDown.clear();
    }

    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (click->button == sf::Mouse::Button::Left) {
            if (settingsBtn.getGlobalBounds().contains(sf::Vector2f(click->position))) {
                settingsMenu.isOpen = !settingsMenu.isOpen;
            }
            if (openingsBtn.getGlobalBounds().contains(sf::Vector2f(click->position))) {
                openingsMenu.isOpen = !openingsMenu.isOpen;
            }
        }
    }
}

void Game::handlePressedAction(GameplayAction action, std::chrono::time_point<std::chrono::high_resolution_clock> keyPressTime) {
    switch (action) {
        case GameplayAction::MoveRight:
            if (!moveRightState.isPressed) {
                moveRightState.press(keyPressTime);
                moveLeftState.release();
                board.movePiece(board.currentPiece, 1);
            }
            break;
        case GameplayAction::MoveLeft:
            if (!moveLeftState.isPressed) {
                moveLeftState.press(keyPressTime);
                moveRightState.release();
                board.movePiece(board.currentPiece, -1);
            }
            break;
        case GameplayAction::RotateClockwise:
            board.rotatePiece(board.currentPiece, 1);
            if (board.currentPiece.grounded) falling.rotate();
            break;
        case GameplayAction::RotateCounterClockwise:
            board.rotatePiece(board.currentPiece, -1);
            if (board.currentPiece.grounded) falling.rotate();
            break;
        case GameplayAction::Rotate180:
            board.rotatePiece(board.currentPiece, 2);
            if (board.currentPiece.grounded) falling.rotate();
            break;
        case GameplayAction::HoldPiece:
            board.holdPiece(board.currentPiece);
            falling.reset();
            break;
        case GameplayAction::HardDrop:
            for (; board.validPosition(board.currentPiece, -1); board.currentPiece.y--);
            if (!board.placePiece(board.currentPiece)) gameOver = true;
            falling.reset();
            break;
        case GameplayAction::SoftDrop:
            for (; board.validPosition(board.currentPiece, -1); board.currentPiece.y--);
            board.currentPiece.grounded = true;
            downPressed = true;
            break;
        case GameplayAction::Undo:
            board.undoPiece();
            falling.timeOnGround = 0;
            falling.timeSinceLastDrop = 0;
            break;
        case GameplayAction::Count:
            break;
    }
}

void Game::handleReleasedAction(GameplayAction action, std::chrono::time_point<std::chrono::high_resolution_clock> keyPressTime) {
    switch (action) {
        case GameplayAction::MoveRight:
            board.updatePiecePosition(board.currentPiece, &moveRightState, keyPressTime);
            releaseTimings.push_back(static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(keyPressTime - moveRightState.startTime).count()));
            moveRightState.release();
            break;
        case GameplayAction::MoveLeft:
            board.updatePiecePosition(board.currentPiece, &moveLeftState, keyPressTime);
            releaseTimings.push_back(static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(keyPressTime - moveLeftState.startTime).count()));
            moveLeftState.release();
            break;
        case GameplayAction::SoftDrop:
            downPressed = false;
            break;
        default:
            break;
    }
}

void Game::processMousePosition(sf::Vector2f mousePosition) {
    if (!settingsBtn.getGlobalBounds().contains(mousePosition)) {
        if (settingsGearAnimationActive == 2) settingsGearAnimationActive = 0;
    } else {
        if (settingsGearAnimationActive != 2) settingsGearAnimationActive = 1;
    }
}

void Game::processGameplayInputBuffer() {
    GameplayInputEvent queuedEvent{};
    while (gameplayInputBuffer.dequeue(queuedEvent)) {
        if (!board.running) continue;
        if (queuedEvent.pressed) handlePressedAction(queuedEvent.action, queuedEvent.timestamp);
        else handleReleasedAction(queuedEvent.action, queuedEvent.timestamp);
    }
}

void Game::handleNonGameplayAction(NonGameplayAction action, sf::RenderWindow& window) {
    switch (action) {
        case NonGameplayAction::ResetGame:
            board.resetGame(10, 20);
            board.held = false;
            gameOver = false;
            falling.reset();
            moveLeftState.release();
            moveRightState.release();
            downPressed = false;
            break;
        case NonGameplayAction::ToggleStatistics:
            displayData = !displayData;
            break;
        case NonGameplayAction::ToggleDebugInfo:
            showDebug = !showDebug;
            break;
        case NonGameplayAction::ExitGame:
            window.close();
            break;
        case NonGameplayAction::ToggleGuide:
            if (board.guide) board.guide->active = !board.guide->active;
            break;
        case NonGameplayAction::PauseGame:
            board.running = !board.running;
            moveLeftState.release();
            moveRightState.release();
            downPressed = false;
            if (board.running) {
                board.currentPiece = originalPieceState;
            } else {
                originalPieceState = board.currentPiece;
                possibleMoves = getPossiblePlacements(board, board.currentPiece);
            }
            break;
        case NonGameplayAction::Count:
            break;
        case NonGameplayAction::PrintBoard:
            for (int i = 0; i < board.grid.size(); i++) {
                for (int j = 0; j < board.grid[i].size() - 1; j++) {
                    std::cout << board.grid[i][j] << ", ";
                }
                std::cout << board.grid[i][board.grid[i].size() - 1];
                std::cout << std::endl;
            }
            break;
    }
}

void Game::updateFalling(float frameLength) {
    if (downPressed) {
        for (; board.validPosition(board.currentPiece, -1); board.currentPiece.y--);
        board.currentPiece.grounded = true;
    }

    if (board.currentPiece.grounded) {
        if (!board.validPosition(board.currentPiece, -1)) {
            falling.timeOnGround += 60 / frameLength;
            if (falling.timeOnGround >= falling.maxTimeGrounded) {
                if (!board.placePiece(board.currentPiece)) gameOver = true;
                falling.reset();
            }
        } else board.currentPiece.grounded = false;
    } else {
        falling.timeSinceLastDrop += 60 / frameLength;
        if (falling.timeSinceLastDrop > 60) {
            board.currentPiece.y--;
            if (!board.validPosition(board.currentPiece, -1)) {
                board.currentPiece.grounded = true;
            }
            falling.timeSinceLastDrop = 0;
        }
    }
}

void Game::update(float frameLength) {
    if (board.running) {
        board.updatePiecePosition(board.currentPiece, &moveRightState, std::chrono::high_resolution_clock::now());
        board.updatePiecePosition(board.currentPiece, &moveLeftState, std::chrono::high_resolution_clock::now());

        updateFalling(frameLength);

        if (DASint != DAS_DELAY.count()) {
            DAS_DELAY = std::chrono::milliseconds(DASint);
            moveLeftState.DAS_DELAY = DAS_DELAY;
            moveRightState.DAS_DELAY = DAS_DELAY;
        }

        if (ARRint != ARR_INTERVAL.count()) {
            ARR_INTERVAL = std::chrono::milliseconds(ARRint);
            moveLeftState.ARR_INTERVAL = ARR_INTERVAL;
            moveRightState.ARR_INTERVAL = ARR_INTERVAL;
        }

        if (gameOver) {
            board.resetGame(board.width, board.height);
            gameOver = false;
        }
    } else if (showPossibleMoves && !possibleMoves.empty() && showDebug) { // Cycle through possible moves for debugging
        timeToCycle++;
        if(timeToCycle >= 60) {
            timeToCycle = 0;
            possibleMovePos = (possibleMovePos+1) % possibleMoves.size();
            Position position = possibleMoves[possibleMovePos];
            board.currentPiece.updatePosition(position);
        }
    }
}

void Game::applySettings(sf::RenderWindow& window) {
    if (frameRateRefrence != frameRate) {
        window.setFramerateLimit(frameRate);
        frameRateRefrence = frameRate;
    }
}

void Game::recordFrameTime(float frameLength) {
    if (1.0f/frameLength > maxFrameTime) maxFrameTime = 1.0f/frameLength;
    frameTimes.push_back(frameLength);
    if (frameTimes.size() > 30) {
        float totalFps = 0.f;
        for (const float frameTime : frameTimes) {
            totalFps += frameTime;
        }
        fps = totalFps / static_cast<float>(frameTimes.size());
        frameTimes.clear();
    }
}

void Game::draw(sf::RenderWindow& window) {
    if (showDebug) {
        std::string status = "FPS: " + std::to_string(static_cast<int>(fps)) +
                             ", Max Frametime: " + std::to_string(static_cast<int>(1000*maxFrameTime)) + 
                             " | Piece X: " + std::to_string(board.currentPiece.x) +
                             ", Piece Y: " + std::to_string(board.currentPiece.y) +
                             ", Max Time Grounded: " + std::to_string(falling.maxTimeGrounded);
        debug(window, status);
    }

    if (settingsGearAnimationActive == 1) {
        float rotation = settingsBtn.getRotation().asDegrees();
        rotation = rotation + (180.f - std::abs(rotation - 180.f))/15 + 1.f;
        if (rotation >= 360.f) {
            settingsBtn.setRotation(sf::degrees(0.f));
            settingsGearAnimationActive = 2;
        } else {
            settingsBtn.setRotation(sf::degrees(rotation));
        }
    }

    if (displayData) {
        drawHistogram(window, releaseTimings, 3 * DAS_DELAY.count());
    } else {
        drawBoard(window, blockTexture, boardBG, board, settings);
    }

    window.draw(settingsBtn);
    window.draw(openingsBtn);
    settingsMenu.draw(window);
    openingsMenu.draw(window);
}
