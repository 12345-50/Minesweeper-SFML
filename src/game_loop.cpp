#include "game_loop.h"
#include "colors.h"
#include "minesweeper_input.h"
#include "constants.h"
#include "settings.h"

#include <iostream>
#include <sstream>
#include <iomanip>
#include <unordered_set>
#include <random>


std::optional<bool> runNormalMode(
    sf::RenderWindow& window,
    MinesweeperGame& game,
    GameSettings& currentSettings,
    std::vector<DifficultyOption>& options,
    sf::Font& font,
    sf::RectangleShape& restartButton,
    sf::Text& restartText,
    sf::RectangleShape& difficultyButton,
    sf::Text& difficultyText,
    sf::Text& minesLeftText,
    sf::Text& timerText,
    sf::RectangleShape& popupBg,
    sf::RectangleShape& closeButton,
    sf::Text& closeText,
    sf::RectangleShape& customWidthBox,
    sf::RectangleShape& customHeightBox,
    sf::RectangleShape& customMinesBox,
    sf::RectangleShape& confirmButton,
    std::string& inputWidthStr,
    std::string& inputHeightStr,
    std::string& inputMinesStr,
    sf::Text& confirmText,
    sf::Text& endText,
    sf::Text& inputWidthText,
    sf::Text& inputHeightText,
    sf::Text& inputMinesText,
    sf::RectangleShape& exitButton,
    sf::Text& exitText
) {
    float character_size = game.getTileSize() * 0.6f;
    bool mouseheld = false;
    int pressedMouseIdx = -1;                  // which tile is pressed
    bool skipNextMouseRelease = false;
    bool restartbuttonpressed = false;
    std::unordered_set<int> dropPressedTiles;  // Tiles to visually "drop" when spacebar is held
    sf::Mouse::Button Heldbutton;              // which mouse button is held
    bool spacebarHeld = false;                 // Track if spacebar is currently held
    int spacebarPressedIdx = -1;               // -1 means no press active
    bool difficultyMenuOpen = false;
    int inputFocus = 0;                        // 0=none, 1=width, 2=height, 3=mines
    float flagRadius = game.getTileSize() * 0.25f;
    bool shouldExitToMenu = false;
    bool showErrorPopup = false;
    std::string errorMessage = "";

    int r = 255, g = 0, b = 0;
    int phase = 0;
    sf::Clock colorClock;

    sf::Clock timerClock;
    int elapsedSeconds = 0;
    bool timerStarted = false;

    sf::Clock caretClock;

    auto openDifficultyMenu = [&]() {
        difficultyMenuOpen = true;
        mouseheld = false;
        pressedMouseIdx = -1;
        };

    auto closeDifficultyMenu = [&]() {
        difficultyMenuOpen = false;
        inputFocus = 0;
        mouseheld = false;
        pressedMouseIdx = -1;
        skipNextMouseRelease = true;
        };

    auto resetGame = [&]() {
        game.reset();
        elapsedSeconds = 0;
        timerStarted = false;
        timerClock.restart();
        };

    game.initialize(9, 9, 10, game.getTileSize(), 2.75f);
    window.create(sf::VideoMode(
        game.getWidth() * game.getTileSize(),
        game.getHeight() * game.getTileSize() + game.getTileSize() * game.getTopBarRatio()
    ), "Minesweeper");
    // Update Restart Button Position
    restartButton.setPosition(
        (window.getSize().x - restartButton.getSize().x) / 2.0f,
        restartButton.getPosition().y
    );

    // Update Restart Text Centering
    sf::FloatRect textBounds = restartText.getLocalBounds();
    restartText.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
    restartText.setPosition(
        restartButton.getPosition().x + restartButton.getSize().x / 2.0f,
        restartButton.getPosition().y + restartButton.getSize().y / 2.0f
    );

    // Update Mines Left Text Position
    minesLeftText.setPosition(
        window.getSize().x - game.getTileSize() * 0.1f,
        minesLeftText.getPosition().y
    );

    // Update EXIT Button Position
    exitButton.setPosition(
        window.getSize().x - exitButton.getSize().x,
        exitButton.getPosition().y
    );

    // Update EXIT Text Centering
    exitText.setPosition(
        exitButton.getPosition().x + exitButton.getSize().x / 2.0f,
        exitButton.getPosition().y + exitButton.getSize().y / 2.0f
    );

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                return std::nullopt;
            }
            // ---------------------- Restart Button ----------------------
            if (showErrorPopup && event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mousePosF = window.mapPixelToCoords({ event.mouseButton.x, event.mouseButton.y });
                bool isOverRestart = restartButton.getGlobalBounds().contains(mousePosF);
                bool isOverPopup = difficultyMenuOpen && popupBg.getGlobalBounds().contains(mousePosF);

                if (isOverRestart && !isOverPopup) {
                    restartbuttonpressed = true;  // Only respond if uncovered part is clicked
                }
            }

            if (event.type == sf::Event::MouseButtonReleased) {
                if (restartbuttonpressed) {
                    sf::Vector2f mousePosF = window.mapPixelToCoords({ event.mouseButton.x, event.mouseButton.y });
                    if (restartButton.getGlobalBounds().contains(mousePosF)) {
                        resetGame();

                        // Close the difficulty menu if it's open
                        if (difficultyMenuOpen) {
                            closeDifficultyMenu();
                        }
                    }
                    restartbuttonpressed = false;
                    continue;
                }
            }
            // Always check if error popup is showing, and ONLY allow clicking OK
            if (showErrorPopup && event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {

                showErrorPopup = false;  // Dismiss popup on any left click

                // BLOCK all other interactions
                continue;
            }

            // Handle difficulty button click to open menu
            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mousePosF = window.mapPixelToCoords({ event.mouseButton.x, event.mouseButton.y });
                
                if (exitButton.getGlobalBounds().contains(mousePosF)) {
                    shouldExitToMenu = true;
                    break;  // Break inner pollEvent
                }

                if (difficultyButton.getGlobalBounds().contains(mousePosF)) {
                    if (difficultyMenuOpen) {
                        closeDifficultyMenu();  // Close if already open
                    }
                    else {
                        openDifficultyMenu();   // Open if not open
                    }
                    continue; // Prevent further processing of this click
                }

                if (difficultyMenuOpen) {
                    // Close button "X"
                    if (closeButton.getGlobalBounds().contains(mousePosF)) {
                        closeDifficultyMenu();
                        continue;
                    }

                    // Click on difficulty options (except custom)
                    for (size_t i = 1; i < options.size() - 1; i++) {
                        if (options[i].box.getGlobalBounds().contains(mousePosF)) {
                            // Update global difficulty values via setters or initializer
                            game.initialize(options[i].getWidth(), options[i].getHeight(), options[i].getMines(), game.getTileSize(), game.getTopBarRatio());

                            // Resize the window here!
                            window.create(sf::VideoMode(game.getWidth() * game.getTileSize(), game.getHeight() * game.getTileSize() + game.getTileSize() * game.getTopBarRatio()), "Minesweeper");

                            // Update Restart Button Position
                            restartButton.setPosition(
                                (window.getSize().x - restartButton.getSize().x) / 2.0f,
                                restartButton.getPosition().y
                            );

                            // Update Restart Text Centering
                            sf::FloatRect textBounds = restartText.getLocalBounds();
                            restartText.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
                            restartText.setPosition(
                                restartButton.getPosition().x + restartButton.getSize().x / 2.0f,
                                restartButton.getPosition().y + restartButton.getSize().y / 2.0f
                            );

                            // Update Mines Left Text Position
                            minesLeftText.setPosition(
                                window.getSize().x - game.getTileSize() * 0.1f,
                                minesLeftText.getPosition().y
                            );

                            // Update EXIT Button Position
                            exitButton.setPosition(
                                window.getSize().x - exitButton.getSize().x,
                                exitButton.getPosition().y
                            );

                            // Update EXIT Text Centering
                            exitText.setPosition(
                                exitButton.getPosition().x + exitButton.getSize().x / 2.0f,
                                exitButton.getPosition().y + exitButton.getSize().y / 2.0f
                            );

                            resetGame();

                            closeDifficultyMenu();

                            //Prevent accidental tile clicks after menu interaction
                            mouseheld = false;
                            pressedMouseIdx = -1;
                        }
                    }

                    // Click on custom difficulty box to focus inputs
                    if (options.back().box.getGlobalBounds().contains(mousePosF)) {
                        inputFocus = 1; // focus on width input by default
                    }

                    // Click on input boxes to focus
                    if (customWidthBox.getGlobalBounds().contains(mousePosF)) inputFocus = 1;
                    else if (customHeightBox.getGlobalBounds().contains(mousePosF)) inputFocus = 2;
                    else if (customMinesBox.getGlobalBounds().contains(mousePosF)) inputFocus = 3;

                    // Click on confirm button
                    if (inputFocus != 0 && confirmButton.getGlobalBounds().contains(mousePosF)) {
                        // Validate inputs
                        if (inputWidthStr.empty() || inputHeightStr.empty() || inputMinesStr.empty()) {
                            errorMessage = "Please fill all fields.";
                            showErrorPopup = true;
                            continue;
                        }

                        // Try to convert strings to integers safely
                        int w = 0, h = 0, m = 0;
                        try {
                            w = std::stoi(inputWidthStr);
                            h = std::stoi(inputHeightStr);
                            m = std::stoi(inputMinesStr);
                        }
                        catch (std::exception& e) {
                            errorMessage =  "Invalid input!\nPlease enter valid numbers.";
                            showErrorPopup = true;
                            continue;
                        }

                        // Check the ranges
                        if (w < MINESWEEPER_MIN_WIDTH || h < MINESWEEPER_MIN_HEIGHT) {
                            errorMessage = "Width must be ≥ " + std::to_string(MINESWEEPER_MIN_WIDTH) +
                                ",\nHeight must be ≥ " + std::to_string(MINESWEEPER_MIN_HEIGHT) + ".";
                            showErrorPopup = true;
                            continue;
                        }

                        if (w > MINESWEEPER_MAX_WIDTH || h > MINESWEEPER_MAX_HEIGHT) {
                            errorMessage = "Width must be \u2264 " + std::to_string(MINESWEEPER_MAX_WIDTH) +
                                ",\nHeight must be \u2264 " + std::to_string(MINESWEEPER_MAX_HEIGHT) + ".";
                            showErrorPopup = true;
                            continue;
                        }

                        if (m <= 0 || m >= w * h) {
                            errorMessage =  "Invalid mine number!";
                            showErrorPopup = true;
                            continue;
                        }

                        // Apply new settings via initialize
                        game.initialize(w, h, m, game.getTileSize(), game.getTopBarRatio());

                        // Resize the window
                        window.create(sf::VideoMode(game.getWidth() * game.getTileSize(), game.getHeight() * game.getTileSize() + game.getTileSize() * game.getTopBarRatio()), "Minesweeper");

                        // Update Restart Button Position
                        restartButton.setPosition(
                            (window.getSize().x - restartButton.getSize().x) / 2.0f,
                            restartButton.getPosition().y
                        );

                        // Update Restart Text Centering
                        sf::FloatRect textBounds = restartText.getLocalBounds();
                        restartText.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
                        restartText.setPosition(
                            restartButton.getPosition().x + restartButton.getSize().x / 2.0f,
                            restartButton.getPosition().y + restartButton.getSize().y / 2.0f
                        );

                        // Update Mines Left Text Position
                        minesLeftText.setPosition(
                            window.getSize().x - game.getTileSize() * 0.1f,
                            minesLeftText.getPosition().y
                        );

                        // Update EXIT Button Position
                        exitButton.setPosition(
                            window.getSize().x - exitButton.getSize().x,
                            exitButton.getPosition().y
                        );

                        // Update EXIT Text Centering
                        exitText.setPosition(
                            exitButton.getPosition().x + exitButton.getSize().x / 2.0f,
                            exitButton.getPosition().y + exitButton.getSize().y / 2.0f
                        );

                        resetGame();
                        closeDifficultyMenu();
                        continue;
                    }

                    // Do not check restart button if click is inside the popup
                    if (popupBg.getGlobalBounds().contains(mousePosF)) {
                        continue; // Click is consumed by popup
                    }
                }
                // Handle restart button (only if not blocked by popup UI)
                if (restartButton.getGlobalBounds().contains(mousePosF)) {
                    restartbuttonpressed = true;
                    continue;
                }

            }

            // Handle typing for custom inputs
            if (difficultyMenuOpen && event.type == sf::Event::TextEntered) {
                if (inputFocus != 0) {
                    if (event.text.unicode >= '0' && event.text.unicode <= '9') {
                        if (inputFocus == 1) inputWidthStr += static_cast<char>(event.text.unicode);
                        else if (inputFocus == 2) inputHeightStr += static_cast<char>(event.text.unicode);
                        else if (inputFocus == 3) inputMinesStr += static_cast<char>(event.text.unicode);
                    }
                    else if (event.text.unicode == 8) { // Backspace
                        if (inputFocus == 1 && !inputWidthStr.empty()) inputWidthStr.pop_back();
                        else if (inputFocus == 2 && !inputHeightStr.empty()) inputHeightStr.pop_back();
                        else if (inputFocus == 3 && !inputMinesStr.empty()) inputMinesStr.pop_back();
                    }
                }
            }

            // ---------------------- Mouse Tile Click ----------------------
            handleMouseTileClick(event, game, window, mouseheld, pressedMouseIdx, Heldbutton, skipNextMouseRelease, difficultyMenuOpen, dropPressedTiles, timerStarted, 0, 0);

            // ---------------------- Spacebar Hold & Release ----------------------
            handleSpacebarHoldRelease(event, game, spacebarHeld, spacebarPressedIdx, dropPressedTiles, window, 0, 0);

        }

        // ==== RGB FLAG COLOR ANIMATION ====
        if (colorClock.getElapsedTime().asMilliseconds() > 16) {
            switch (phase) {
            case 0: g += 5; if (g >= 255) { g = 255; phase = 1; } break;
            case 1: r -= 5; if (r <= 0) { r = 0;   phase = 2; } break;
            case 2: b += 5; if (b >= 255) { b = 255; phase = 3; } break;
            case 3: g -= 5; if (g <= 0) { g = 0;   phase = 4; } break;
            case 4: r += 5; if (r >= 255) { r = 255; phase = 5; } break;
            case 5: b -= 5; if (b <= 0) { b = 0;   phase = 0; } break;
            }
            colorClock.restart();
        }

        sf::Color animatedColor = getBrightnessAdjustedColor(r, g, b, currentSettings.brightness);

        // ==== TIMER ====
        if (timerStarted && !game.isGameOver()) {
            if (timerClock.getElapsedTime().asSeconds() >= 1.f) {
                if (elapsedSeconds < 999) {
                    elapsedSeconds++;
                }
                timerClock.restart();
            }
        }

        // ==== DRAWING ====
        window.clear(sf::Color::Black);

        // Draw top bar background with lighter RGB cycling color (flags color but lighter)
        sf::RectangleShape topBarBackground(sf::Vector2f(window.getSize().x, game.getTileSize()* game.getTopBarRatio())); // height a bit more than restart button area
        topBarBackground.setPosition(0, 0);
        topBarBackground.setFillColor(getBrightnessAdjustedColor(130.f, 200.f, 160.f, currentSettings.brightness));

        window.draw(topBarBackground);

        // Get mouse pos in world coordinates
        sf::Vector2i mousePixel = sf::Mouse::getPosition(window);
        sf::Vector2f mouseWorld = window.mapPixelToCoords(mousePixel);

        // Compute which tile the mouse is over
        int hoverIdx = -1;  // Default to no hover

        // Only allow hover if mouse is NOT on the restart button
        if (!difficultyMenuOpen && !restartButton.getGlobalBounds().contains(mouseWorld)) {
            float tileAreaBottom = game.getTileSize() * game.getTopBarRatio() + game.getTileSize() * game.getHeight();

            if (mouseWorld.y >= game.getTileSize() * game.getTopBarRatio() && mouseWorld.y < tileAreaBottom &&
                mouseWorld.x >= 0 && mouseWorld.x < game.getWidth() * game.getTileSize()) {

                int mouseTileX = static_cast<int>(mouseWorld.x) / game.getTileSize();
                int mouseTileY = (static_cast<int>(mouseWorld.y - game.getTileSize() * game.getTopBarRatio())) / game.getTileSize();
                hoverIdx = mouseTileY * game.getWidth() + mouseTileX;  // 0-based index
            }
        }

        sf::Color redColor = getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness);
        sf::Color safeColor = getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness);
        sf::Color concaveColor = getBrightnessAdjustedColor(60.f, 60.f, 60.f, currentSettings.brightness);
        sf::Color hoverColor = getBrightnessAdjustedColor(140.f, 140.f, 140.f, currentSettings.brightness);
        sf::Color normalHiddenColor = getBrightnessAdjustedColor(100.f, 100.f, 100.f, currentSettings.brightness);

        //loop through every cell
        for (int i = 0; i < game.getBoardSize(); i++) {
            int x = (i % game.getWidth()) * game.getTileSize();
            int y = (i / game.getWidth()) * game.getTileSize() + game.getTileSize() * game.getTopBarRatio();

            sf::RectangleShape tile(sf::Vector2f(game.getTileSize() - 2, game.getTileSize() - 2));
            tile.setPosition(x + 1, y + 1);

            if (game.isRevealed(i)) {
                if (game.getCellValue(i) == -1) {
                    tile.setFillColor(redColor);
                }
                else {
                    tile.setFillColor(safeColor);  // Revealed safe
                }
            }
            else {
                // check for spacebar drop effect
                if (dropPressedTiles.count(i)) {
                    tile.setFillColor(concaveColor);  // Darker concave effect
                    tile.setOutlineThickness(0);
                }
                // check for mouse press concave effect
                else if (mouseheld && pressedMouseIdx == i) {
                    tile.setFillColor(concaveColor);  // Darker concave effect
                    tile.setOutlineThickness(0);
                }
                // hover effect (only if no press is happening)
                else if (!mouseheld && !spacebarHeld && i == hoverIdx) {
                    tile.setFillColor(hoverColor);  // Hover effect
                    tile.setOutlineColor(safeColor);
                    tile.setOutlineThickness(1.5f);
                }
                else {
                    tile.setFillColor(normalHiddenColor);  // Normal hidden
                    tile.setOutlineThickness(0);
                }
            }

            window.draw(tile);

            if (game.isFlagged(i) && !game.isRevealed(i)) {
                // ---- Draw flag pole ----
                float poleWidth = game.getTileSize() * 0.06f;
                float poleHeight = game.getTileSize() * 0.75f;

                sf::RectangleShape pole(sf::Vector2f(poleWidth, poleHeight));
                pole.setFillColor(animatedColor);  // dark grey pole

                float centerX = x + game.getTileSize() / 2.0f;
                float centerY = y + game.getTileSize() / 2.0f;

                pole.setOrigin(poleWidth / 2.f, poleHeight / 2.f);
                pole.setPosition(centerX - flagRadius * 0.5f, centerY);

                window.draw(pole);

                // ---- Draw triangle flag at the TOP of the pole ----
                sf::CircleShape triangle(flagRadius, 3);
                triangle.setFillColor(animatedColor);

                triangle.setOrigin(flagRadius, flagRadius);

                // Adjust triangle to be at the top of the pole
                float triangleX = centerX + flagRadius * 0.3f;
                float triangleY = centerY - poleHeight / 2.f + flagRadius;  // Near the top of the pole

                triangle.setPosition(triangleX, triangleY);
                triangle.setRotation(90);  // Rotate to point right

                window.draw(triangle);
            }

            if (game.isRevealed(i) && game.getCellValue(i) > 0) {
                sf::Text text;
                text.setFont(font);
                text.setString(std::to_string(game.getCellValue(i)));
                text.setCharacterSize(character_size);
                text.setFillColor(getNumberColor(game.getCellValue(i),currentSettings.brightness));
                sf::FloatRect textBounds = text.getLocalBounds();
                text.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
                text.setPosition(x + game.getTileSize() / 2.0f, y + game.getTileSize() / 2.0f);
                window.draw(text);
            }
        }


        // Hover effect of restart button
        bool isHoverRestart = restartButton.getGlobalBounds().contains(mouseWorld)
            && (!difficultyMenuOpen || !popupBg.getGlobalBounds().contains(mouseWorld));
        // Draw restart button with convex/concave effect
        if (restartbuttonpressed && isHoverRestart) {
            // Pressed (concave)
            restartButton.setFillColor(getBrightnessAdjustedColor(180.f, 180.f, 180.f, currentSettings.brightness));
            restartButton.setOutlineColor(getBrightnessAdjustedColor(70.f, 70.f, 70.f, currentSettings.brightness));
            restartButton.setOutlineThickness(2);

            // Draw "shadow" by drawing extra rects on top-left dark, bottom-right light for pressed effect
        }
        else if (isHoverRestart) {
            // Hover (convex highlight)
            restartButton.setFillColor(getBrightnessAdjustedColor(220.f, 220.f, 220.f, currentSettings.brightness));
            restartButton.setOutlineColor(getBrightnessAdjustedColor(100.f, 100.f, 100.f, currentSettings.brightness));
            restartButton.setOutlineThickness(2);
        }
        else {
            // Normal (convex)
            restartButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));
            restartButton.setOutlineColor(getBrightnessAdjustedColor(150.f, 150.f, 150.f, currentSettings.brightness));
            restartButton.setOutlineThickness(2);
        }

        window.draw(restartButton);
        window.draw(restartText);

        int minesLeft = game.getMineCount() - game.getFlagCount();
        if (minesLeft < 0) minesLeft = 0; // so that there is no negative number

        // Always update the text string each frame
        std::ostringstream oss;
        oss << std::setw(3) << std::setfill('0') << minesLeft;
        minesLeftText.setString(oss.str());


        sf::FloatRect textBounds = minesLeftText.getLocalBounds();
        minesLeftText.setOrigin(textBounds.left + textBounds.width, textBounds.top + textBounds.height / 2.0f);


        window.draw(minesLeftText);

        // timer
        std::ostringstream timerSS;
        timerSS << std::setw(3) << std::setfill('0') << elapsedSeconds;
        timerText.setString(timerSS.str());
        window.draw(timerText);

        if (difficultyButton.getGlobalBounds().contains(mouseWorld)) {
            difficultyButton.setFillColor(getBrightnessAdjustedColor(220.f, 220.f, 220.f, currentSettings.brightness));
        }
        else {
            difficultyButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));
        }

        if (exitButton.getGlobalBounds().contains(mouseWorld)) {
            exitButton.setFillColor(getBrightnessAdjustedColor(220.f, 80.f, 80.f, currentSettings.brightness));  // brighter red on hover
            exitText.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));          // maybe white text on hover
        }
        else {
            exitButton.setFillColor(getBrightnessAdjustedColor(180.f, 50.f, 50.f, currentSettings.brightness));  // normal darker red
            exitText.setFillColor(sf::Color::Black);          // normal text color
        }

        window.draw(difficultyButton);
        window.draw(difficultyText);
        window.draw(exitButton);
        window.draw(exitText);

        // Draw popup if open
        if (difficultyMenuOpen) {
            window.draw(popupBg);        // draw background first
            window.draw(closeButton);
            window.draw(closeText);

            // Hover effect for options[1] to options[4]
            for (size_t i = 1; i <= 4; i++) {
                if (options[i].box.getGlobalBounds().contains(mouseWorld)) {
                    options[i].box.setFillColor(getBrightnessAdjustedColor(180.f, 180.f, 250.f, currentSettings.brightness));  // Hover color
                }
                else {
                    options[i].box.setFillColor(getBrightnessAdjustedColor(220.f, 220.f, 220.f, currentSettings.brightness));  // Normal color
                }
            }

            // Hover effect for "X" button
            if (closeButton.getGlobalBounds().contains(mouseWorld)) {
                closeButton.setFillColor(getBrightnessAdjustedColor(220.f, 80.f, 80.f, currentSettings.brightness));  // Hover red
            }
            else {
                closeButton.setFillColor(getBrightnessAdjustedColor(180.f, 50.f, 50.f, currentSettings.brightness));  // Normal red
            }

            // Draw difficulty options boxes and text
            for (const auto& opt : options) {
                window.draw(opt.box);
                window.draw(opt.nameText);
                window.draw(opt.widthText);
                window.draw(opt.heightText);
                window.draw(opt.minesText);
            }

            // Draw input boxes and texts (if focused)
            // Always show input fields when the difficulty menu is open
            {   
                if (inputFocus != 0) {
                    window.draw(confirmButton);
                    window.draw(confirmText);
                }

                // Update input text strings
                inputWidthText.setString(inputWidthStr.empty() ? "Width" : inputWidthStr);
                inputHeightText.setString(inputHeightStr.empty() ? "Height" : inputHeightStr);
                inputMinesText.setString(inputMinesStr.empty() ? "Mines" : inputMinesStr);

                auto centerTextInBox = [](sf::Text& text, const sf::RectangleShape& box) {
                    sf::FloatRect bounds = text.getLocalBounds();
                    text.setOrigin(0.f, bounds.top + bounds.height / 2.f);
                    text.setPosition(box.getPosition().x + 5.f, box.getPosition().y + box.getSize().y / 2.f);
                    };

                centerTextInBox(inputWidthText, customWidthBox);
                centerTextInBox(inputHeightText, customHeightBox);
                centerTextInBox(inputMinesText, customMinesBox);

                window.draw(customWidthBox);
                window.draw(inputWidthText);
                window.draw(customHeightBox);
                window.draw(inputHeightText);
                window.draw(customMinesBox);
                window.draw(inputMinesText);
            }
            bool overAnyInputBox = difficultyMenuOpen && (
                customWidthBox.getGlobalBounds().contains(mouseWorld) ||
                customHeightBox.getGlobalBounds().contains(mouseWorld) ||
                customMinesBox.getGlobalBounds().contains(mouseWorld)
                );

            static sf::Cursor arrowCursor, textCursor;
            static bool cursorsLoaded = false;
            if (!cursorsLoaded) {
                arrowCursor.loadFromSystem(sf::Cursor::Arrow);
                textCursor.loadFromSystem(sf::Cursor::Text);
                cursorsLoaded = true;
            }

            window.setMouseCursor(overAnyInputBox ? textCursor : arrowCursor);
        }
        if (game.isGameOver()) {
            if (game.isWin()) {  // Check win condition
                endText.setString("WIN");
                endText.setFillColor(getBrightnessAdjustedColor(0.f, 0.f, 150.f, currentSettings.brightness));  // Dark blue
            }
            else {
                endText.setString("LOSE");
                endText.setFillColor(getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness));
            }
            // Center the text horizontally
            sf::FloatRect textBounds = endText.getLocalBounds();
            float xPos = restartButton.getPosition().x + restartButton.getSize().x / 2.f;

            endText.setOrigin(textBounds.left + textBounds.width / 2.f, textBounds.top + textBounds.height / 2.f);
            endText.setPosition(xPos, difficultyText.getPosition().y);

            window.draw(endText);
        }

        //cursor
        bool showCaret = caretClock.getElapsedTime().asSeconds() < 0.5f;

        auto drawCaret = [&](sf::Text& inputText) {
            if (!showCaret) return;

            sf::FloatRect bounds = inputText.getGlobalBounds();
            float caretX = bounds.left + bounds.width + 2.f; // just after the text
            float caretY = bounds.top;

            float caretHeight = game.getTileSize() * 0.36f;

            sf::RectangleShape caret(sf::Vector2f(1.f, caretHeight));
            caret.setFillColor(sf::Color::Black);
            caret.setPosition(caretX, caretY + (bounds.height - caretHeight) / 2.f);
            window.draw(caret);
            };


        // Only draw caret for focused box
        if (inputFocus == 1) drawCaret(inputWidthText);
        else if (inputFocus == 2) drawCaret(inputHeightText);
        else if (inputFocus == 3) drawCaret(inputMinesText);

        // Reset blinking cycle every 1s
        if (caretClock.getElapsedTime().asSeconds() > 1.f) {
            caretClock.restart();
        }

        if (shouldExitToMenu)
            return true;

        if (showErrorPopup) {
            float boxWidth = game.getTileSize() * 6;
            float boxHeight = game.getTileSize() * 2.5f;
            sf::Vector2f center(window.getSize().x / 2.f, window.getSize().y / 2.f);

            sf::RectangleShape popupBox(sf::Vector2f(boxWidth, boxHeight));
            popupBox.setOrigin(boxWidth / 2.f, boxHeight / 2.f);
            popupBox.setPosition(center);
            popupBox.setFillColor(getBrightnessAdjustedColor(250.f, 220.f, 220.f, currentSettings.brightness));
            popupBox.setOutlineColor(sf::Color::Black);
            popupBox.setOutlineThickness(2);

            sf::Text popupText;
            popupText.setFont(font);
            popupText.setCharacterSize(static_cast<unsigned int>(character_size * 0.7f));
            popupText.setFillColor(sf::Color::Black);
            popupText.setString(sf::String::fromUtf8(errorMessage.begin(), errorMessage.end()));
            sf::FloatRect textBounds = popupText.getLocalBounds();
            popupText.setOrigin(textBounds.left + textBounds.width / 2.f, textBounds.top + textBounds.height / 2.f);
            popupText.setPosition(center.x, center.y - game.getTileSize() * 0.4f);

            // Draw everything
            window.draw(popupBox);
            window.draw(popupText);

            // --- Small hint at bottom ---
            sf::Text hintText("Click to continue", font, static_cast<unsigned int>(character_size * 0.5f));
            hintText.setFillColor(getBrightnessAdjustedColor(80.f, 80.f, 80.f, currentSettings.brightness));  // Light gray
            sf::FloatRect hintBounds = hintText.getLocalBounds();
            hintText.setOrigin(hintBounds.left + hintBounds.width / 2.f, hintBounds.top + hintBounds.height / 2.f);
            hintText.setPosition(center.x, center.y + boxHeight / 2.f - game.getTileSize() * 0.35f);

            window.draw(hintText);
        }

        window.display();

    }
}

std::optional<bool> runNormalMode2(
    sf::RenderWindow& window,
    MinesweeperGame& game,
    GameSettings& currentSettings,
    std::vector<DifficultyOption>& options,
    sf::Font& font,
    sf::RectangleShape& restartButton,
    sf::Text& restartText,
    sf::RectangleShape& difficultyButton,
    sf::Text& difficultyText,
    sf::Text& minesLeftText,
    sf::Text& timerText,
    sf::RectangleShape& popupBg,
    sf::RectangleShape& closeButton,
    sf::Text& closeText,
    sf::RectangleShape& customWidthBox,
    sf::RectangleShape& customHeightBox,
    sf::RectangleShape& customMinesBox,
    sf::RectangleShape& confirmButton,
    std::string& inputWidthStr,
    std::string& inputHeightStr,
    std::string& inputMinesStr,
    sf::Text& confirmText,
    sf::Text& endText,
    sf::Text& inputWidthText,
    sf::Text& inputHeightText,
    sf::Text& inputMinesText,
    sf::RectangleShape& exitButton,
    sf::Text& exitText
) {
    float character_size = game.getTileSize() * 0.6f;
    bool skipNextMouseRelease = false;
    std::unordered_set<int> dropPressedTiles;  // Tiles to visually "drop" when spacebar is held
    sf::Mouse::Button Heldbutton;              // which mouse button is held
    bool difficultyMenuOpen = false;
    int inputFocus = 0;                        // 0=none, 1=width, 2=height, 3=mines
    float flagRadius = game.getTileSize() * 0.25f;
    bool shouldExitToMenu = false;
    bool showErrorPopup = false;
    std::string errorMessage = "";
    bool spacebarHeld = false;
    bool mouseheld = false;

    int r = 255, g = 0, b = 0;
    int phase = 0;
    sf::Clock colorClock;

    sf::Clock timerClock;
    int elapsedSeconds = 0;
    bool timerStarted = false;

    sf::Clock caretClock;

    auto openDifficultyMenu = [&]() {
        difficultyMenuOpen = true;
        mouseheld = false;
        spacebarHeld = false;
        };

    auto closeDifficultyMenu = [&]() {
        difficultyMenuOpen = false;
        inputFocus = 0;
        skipNextMouseRelease = true;
        mouseheld = false;
        spacebarHeld = false;
        };

    auto resetGame = [&]() {
        game.reset();
        mouseheld = false;
        spacebarHeld = false;
        elapsedSeconds = 0;
        timerStarted = false;
        timerClock.restart();
        };

    game.initialize(9, 9, 10, game.getTileSize(), 2.75f);
    window.create(sf::VideoMode(
        game.getWidth() * game.getTileSize(),
        game.getHeight() * game.getTileSize() + game.getTileSize() * game.getTopBarRatio()
    ), "Minesweeper");
    // Update Restart Button Position
    restartButton.setPosition(
        (window.getSize().x - restartButton.getSize().x) / 2.0f,
        restartButton.getPosition().y
    );

    // Update Restart Text Centering
    sf::FloatRect textBounds = restartText.getLocalBounds();
    restartText.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
    restartText.setPosition(
        restartButton.getPosition().x + restartButton.getSize().x / 2.0f,
        restartButton.getPosition().y + restartButton.getSize().y / 2.0f
    );

    // Update Mines Left Text Position
    minesLeftText.setPosition(
        window.getSize().x - game.getTileSize() * 0.1f,
        minesLeftText.getPosition().y
    );

    // Update EXIT Button Position
    exitButton.setPosition(
        window.getSize().x - exitButton.getSize().x,
        exitButton.getPosition().y
    );

    // Update EXIT Text Centering
    exitText.setPosition(
        exitButton.getPosition().x + exitButton.getSize().x / 2.0f,
        exitButton.getPosition().y + exitButton.getSize().y / 2.0f
    );

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                return std::nullopt;
            }
            // ---------------------- Restart Button ----------------------
            if (showErrorPopup && event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mousePosF = window.mapPixelToCoords({ event.mouseButton.x, event.mouseButton.y });
                bool isOverRestart = restartButton.getGlobalBounds().contains(mousePosF);
                bool isOverPopup = difficultyMenuOpen && popupBg.getGlobalBounds().contains(mousePosF);

                if (isOverRestart && !isOverPopup) {
                    resetGame();

                    // Close the difficulty menu if it's open
                    if (difficultyMenuOpen) {
                        closeDifficultyMenu();
                    }
                    continue;
                }
            }

            // Always check if error popup is showing, and ONLY allow clicking OK
            if (showErrorPopup && event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {

                showErrorPopup = false;  // Dismiss popup on any left click

                // BLOCK all other interactions
                continue;
            }

            // Handle difficulty button click to open menu
            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mousePosF = window.mapPixelToCoords({ event.mouseButton.x, event.mouseButton.y });

                if (exitButton.getGlobalBounds().contains(mousePosF)) {
                    shouldExitToMenu = true;
                    break;  // Break inner pollEvent
                }

                if (difficultyButton.getGlobalBounds().contains(mousePosF)) {
                    if (difficultyMenuOpen) {
                        closeDifficultyMenu();  // Close if already open
                    }
                    else {
                        openDifficultyMenu();   // Open if not open
                    }
                    continue; // Prevent further processing of this click
                }

                if (difficultyMenuOpen) {
                    // Close button "X"
                    if (closeButton.getGlobalBounds().contains(mousePosF)) {
                        closeDifficultyMenu();
                        continue;
                    }

                    // Click on difficulty options (except custom)
                    for (size_t i = 1; i < options.size() - 1; i++) {
                        if (options[i].box.getGlobalBounds().contains(mousePosF)) {
                            // Update global difficulty values via setters or initializer
                            game.initialize(options[i].getWidth(), options[i].getHeight(), options[i].getMines(), game.getTileSize(), game.getTopBarRatio());

                            // Resize the window here!
                            window.create(sf::VideoMode(game.getWidth() * game.getTileSize(), game.getHeight() * game.getTileSize() + game.getTileSize() * game.getTopBarRatio()), "Minesweeper");

                            // Update Restart Button Position
                            restartButton.setPosition(
                                (window.getSize().x - restartButton.getSize().x) / 2.0f,
                                restartButton.getPosition().y
                            );

                            // Update Restart Text Centering
                            sf::FloatRect textBounds = restartText.getLocalBounds();
                            restartText.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
                            restartText.setPosition(
                                restartButton.getPosition().x + restartButton.getSize().x / 2.0f,
                                restartButton.getPosition().y + restartButton.getSize().y / 2.0f
                            );

                            // Update Mines Left Text Position
                            minesLeftText.setPosition(
                                window.getSize().x - game.getTileSize() * 0.1f,
                                minesLeftText.getPosition().y
                            );

                            // Update EXIT Button Position
                            exitButton.setPosition(
                                window.getSize().x - exitButton.getSize().x,
                                exitButton.getPosition().y
                            );

                            // Update EXIT Text Centering
                            exitText.setPosition(
                                exitButton.getPosition().x + exitButton.getSize().x / 2.0f,
                                exitButton.getPosition().y + exitButton.getSize().y / 2.0f
                            );

                            resetGame();

                            closeDifficultyMenu();

                        }
                    }

                    // Click on custom difficulty box to focus inputs
                    if (options.back().box.getGlobalBounds().contains(mousePosF)) {
                        inputFocus = 1; // focus on width input by default
                    }

                    // Click on input boxes to focus
                    if (customWidthBox.getGlobalBounds().contains(mousePosF)) inputFocus = 1;
                    else if (customHeightBox.getGlobalBounds().contains(mousePosF)) inputFocus = 2;
                    else if (customMinesBox.getGlobalBounds().contains(mousePosF)) inputFocus = 3;

                    // Click on confirm button
                    if (inputFocus != 0 && confirmButton.getGlobalBounds().contains(mousePosF)) {
                        // Validate inputs
                        if (inputWidthStr.empty() || inputHeightStr.empty() || inputMinesStr.empty()) {
                            errorMessage = "Please fill all fields.";
                            showErrorPopup = true;
                            continue;
                        }

                        // Try to convert strings to integers safely
                        int w = 0, h = 0, m = 0;
                        try {
                            w = std::stoi(inputWidthStr);
                            h = std::stoi(inputHeightStr);
                            m = std::stoi(inputMinesStr);
                        }
                        catch (std::exception& e) {
                            errorMessage = "Invalid input!\nPlease enter valid numbers.";
                            showErrorPopup = true;
                            continue;
                        }

                        // Check the ranges
                        if (w < MINESWEEPER_MIN_WIDTH || h < MINESWEEPER_MIN_HEIGHT) {
                            errorMessage = "Width must be ≥ " + std::to_string(MINESWEEPER_MIN_WIDTH) +
                                ",\nHeight must be ≥ " + std::to_string(MINESWEEPER_MIN_HEIGHT) + ".";
                            showErrorPopup = true;
                            continue;
                        }

                        if (w > MINESWEEPER_MAX_WIDTH || h > MINESWEEPER_MAX_HEIGHT) {
                            errorMessage = "Width must be \u2264 " + std::to_string(MINESWEEPER_MAX_WIDTH) +
                                ",\nHeight must be \u2264 " + std::to_string(MINESWEEPER_MAX_HEIGHT) + ".";
                            showErrorPopup = true;
                            continue;
                        }

                        if (m <= 0 || m >= w * h) {
                            errorMessage = "Invalid mine number!";
                            showErrorPopup = true;
                            continue;
                        }

                        // Apply new settings via initialize
                        game.initialize(w, h, m, game.getTileSize(), game.getTopBarRatio());

                        // Resize the window
                        window.create(sf::VideoMode(game.getWidth() * game.getTileSize(), game.getHeight() * game.getTileSize() + game.getTileSize() * game.getTopBarRatio()), "Minesweeper");

                        // Update Restart Button Position
                        restartButton.setPosition(
                            (window.getSize().x - restartButton.getSize().x) / 2.0f,
                            restartButton.getPosition().y
                        );

                        // Update Restart Text Centering
                        sf::FloatRect textBounds = restartText.getLocalBounds();
                        restartText.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
                        restartText.setPosition(
                            restartButton.getPosition().x + restartButton.getSize().x / 2.0f,
                            restartButton.getPosition().y + restartButton.getSize().y / 2.0f
                        );

                        // Update Mines Left Text Position
                        minesLeftText.setPosition(
                            window.getSize().x - game.getTileSize() * 0.1f,
                            minesLeftText.getPosition().y
                        );

                        // Update EXIT Button Position
                        exitButton.setPosition(
                            window.getSize().x - exitButton.getSize().x,
                            exitButton.getPosition().y
                        );

                        // Update EXIT Text Centering
                        exitText.setPosition(
                            exitButton.getPosition().x + exitButton.getSize().x / 2.0f,
                            exitButton.getPosition().y + exitButton.getSize().y / 2.0f
                        );

                        resetGame();
                        closeDifficultyMenu();
                        continue;
                    }

                    // Do not check restart button if click is inside the popup
                    if (popupBg.getGlobalBounds().contains(mousePosF)) {
                        continue; // Click is consumed by popup
                    }
                }
                // Handle restart button (only if not blocked by popup UI)
                if (restartButton.getGlobalBounds().contains(mousePosF)) {
                    resetGame();

                    // Close the difficulty menu if it's open
                    if (difficultyMenuOpen) {
                        closeDifficultyMenu();
                    }
                    continue;
                }

            }

            // Handle typing for custom inputs
            if (difficultyMenuOpen && event.type == sf::Event::TextEntered) {
                if (inputFocus != 0) {
                    if (event.text.unicode >= '0' && event.text.unicode <= '9') {
                        if (inputFocus == 1) inputWidthStr += static_cast<char>(event.text.unicode);
                        else if (inputFocus == 2) inputHeightStr += static_cast<char>(event.text.unicode);
                        else if (inputFocus == 3) inputMinesStr += static_cast<char>(event.text.unicode);
                    }
                    else if (event.text.unicode == 8) { // Backspace
                        if (inputFocus == 1 && !inputWidthStr.empty()) inputWidthStr.pop_back();
                        else if (inputFocus == 2 && !inputHeightStr.empty()) inputHeightStr.pop_back();
                        else if (inputFocus == 3 && !inputMinesStr.empty()) inputMinesStr.pop_back();
                    }
                }
            }

            // ---------------------- Mouse Tile Click ----------------------
            handleMouseTileClick2(event, game, window, mouseheld, Heldbutton, skipNextMouseRelease, difficultyMenuOpen, dropPressedTiles, timerStarted, 0, 0);

            // ---------------------- Spacebar Hold & Release ----------------------
            handleSpacebarHoldRelease2(event, game, spacebarHeld, dropPressedTiles, window, 0, 0);

        }

        // ==== RGB FLAG COLOR ANIMATION ====
        if (colorClock.getElapsedTime().asMilliseconds() > 16) {
            switch (phase) {
            case 0: g += 5; if (g >= 255) { g = 255; phase = 1; } break;
            case 1: r -= 5; if (r <= 0) { r = 0;   phase = 2; } break;
            case 2: b += 5; if (b >= 255) { b = 255; phase = 3; } break;
            case 3: g -= 5; if (g <= 0) { g = 0;   phase = 4; } break;
            case 4: r += 5; if (r >= 255) { r = 255; phase = 5; } break;
            case 5: b -= 5; if (b <= 0) { b = 0;   phase = 0; } break;
            }
            colorClock.restart();
        }

        sf::Color animatedColor = getBrightnessAdjustedColor(r, g, b, currentSettings.brightness);

        // ==== TIMER ====
        if (timerStarted && !game.isGameOver()) {
            if (timerClock.getElapsedTime().asSeconds() >= 1.f) {
                if (elapsedSeconds < 999) {
                    elapsedSeconds++;
                }
                timerClock.restart();
            }
        }

        // ==== DRAWING ====
        window.clear(sf::Color::Black);

        // Draw top bar background with lighter RGB cycling color (flags color but lighter)
        sf::RectangleShape topBarBackground(sf::Vector2f(window.getSize().x, game.getTileSize() * game.getTopBarRatio())); // height a bit more than restart button area
        topBarBackground.setPosition(0, 0);
        topBarBackground.setFillColor(getBrightnessAdjustedColor(130.f, 200.f, 160.f, currentSettings.brightness));

        window.draw(topBarBackground);

        // Get mouse pos in world coordinates
        sf::Vector2i mousePixel = sf::Mouse::getPosition(window);
        sf::Vector2f mouseWorld = window.mapPixelToCoords(mousePixel);

        // Compute which tile the mouse is over
        int hoverIdx = -1;  // Default to no hover

        // Only allow hover if mouse is NOT on the restart button
        if (!difficultyMenuOpen && !restartButton.getGlobalBounds().contains(mouseWorld)) {
            float tileAreaBottom = game.getTileSize() * game.getTopBarRatio() + game.getTileSize() * game.getHeight();

            if (mouseWorld.y >= game.getTileSize() * game.getTopBarRatio() && mouseWorld.y < tileAreaBottom &&
                mouseWorld.x >= 0 && mouseWorld.x < game.getWidth() * game.getTileSize()) {

                int mouseTileX = static_cast<int>(mouseWorld.x) / game.getTileSize();
                int mouseTileY = (static_cast<int>(mouseWorld.y - game.getTileSize() * game.getTopBarRatio())) / game.getTileSize();
                hoverIdx = mouseTileY * game.getWidth() + mouseTileX;  // 0-based index
            }
        }

        sf::Color redColor = getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness);
        sf::Color safeColor = getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness);
        sf::Color concaveColor = getBrightnessAdjustedColor(60.f, 60.f, 60.f, currentSettings.brightness);
        sf::Color hoverColor = getBrightnessAdjustedColor(140.f, 140.f, 140.f, currentSettings.brightness);
        sf::Color normalHiddenColor = getBrightnessAdjustedColor(100.f, 100.f, 100.f, currentSettings.brightness);

        //loop through every cell
        for (int i = 0; i < game.getBoardSize(); i++) {
            int x = (i % game.getWidth()) * game.getTileSize();
            int y = (i / game.getWidth()) * game.getTileSize() + game.getTileSize() * game.getTopBarRatio();

            sf::RectangleShape tile(sf::Vector2f(game.getTileSize() - 2, game.getTileSize() - 2));
            tile.setPosition(x + 1, y + 1);

            if (game.isRevealed(i)) {
                if (game.getCellValue(i) == -1) {
                    tile.setFillColor(redColor);
                }
                else {
                    tile.setFillColor(safeColor);  // Revealed safe
                }
            }
            else {
                // check for spacebar drop effect
                if (dropPressedTiles.count(i)) {
                    tile.setFillColor(concaveColor);  // Darker concave effect
                    tile.setOutlineThickness(0);
                }
                // hover effect (only if no press is happening)
                else if (!mouseheld && !spacebarHeld && i == hoverIdx) {
                    tile.setFillColor(hoverColor);  // Hover effect
                    tile.setOutlineColor(safeColor);
                    tile.setOutlineThickness(1.5f);
                }
                else {
                    tile.setFillColor(normalHiddenColor);  // Normal hidden
                    tile.setOutlineThickness(0);
                }
            }

            window.draw(tile);

            if (game.isFlagged(i) && !game.isRevealed(i)) {
                // ---- Draw flag pole ----
                float poleWidth = game.getTileSize() * 0.06f;
                float poleHeight = game.getTileSize() * 0.75f;

                sf::RectangleShape pole(sf::Vector2f(poleWidth, poleHeight));
                pole.setFillColor(animatedColor);  // dark grey pole

                float centerX = x + game.getTileSize() / 2.0f;
                float centerY = y + game.getTileSize() / 2.0f;

                pole.setOrigin(poleWidth / 2.f, poleHeight / 2.f);
                pole.setPosition(centerX - flagRadius * 0.5f, centerY);

                window.draw(pole);

                // ---- Draw triangle flag at the TOP of the pole ----
                sf::CircleShape triangle(flagRadius, 3);
                triangle.setFillColor(animatedColor);

                triangle.setOrigin(flagRadius, flagRadius);

                // Adjust triangle to be at the top of the pole
                float triangleX = centerX + flagRadius * 0.3f;
                float triangleY = centerY - poleHeight / 2.f + flagRadius;  // Near the top of the pole

                triangle.setPosition(triangleX, triangleY);
                triangle.setRotation(90);  // Rotate to point right

                window.draw(triangle);
            }

            if (game.isRevealed(i) && game.getCellValue(i) > 0) {
                sf::Text text;
                text.setFont(font);
                text.setString(std::to_string(game.getCellValue(i)));
                text.setCharacterSize(character_size);
                text.setFillColor(getNumberColor(game.getCellValue(i), currentSettings.brightness));
                sf::FloatRect textBounds = text.getLocalBounds();
                text.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
                text.setPosition(x + game.getTileSize() / 2.0f, y + game.getTileSize() / 2.0f);
                window.draw(text);
            }
        }


        // Hover effect of restart button
        bool isHoverRestart = restartButton.getGlobalBounds().contains(mouseWorld)
            && (!difficultyMenuOpen || !popupBg.getGlobalBounds().contains(mouseWorld));

        if (isHoverRestart) {
            // Hover (convex highlight)
            restartButton.setFillColor(getBrightnessAdjustedColor(220.f, 220.f, 220.f, currentSettings.brightness));
            restartButton.setOutlineColor(getBrightnessAdjustedColor(100.f, 100.f, 100.f, currentSettings.brightness));
            restartButton.setOutlineThickness(2);
        }
        else {
            // Normal (convex)
            restartButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));
            restartButton.setOutlineColor(getBrightnessAdjustedColor(150.f, 150.f, 150.f, currentSettings.brightness));
            restartButton.setOutlineThickness(2);
        }

        window.draw(restartButton);
        window.draw(restartText);

        int minesLeft = game.getMineCount() - game.getFlagCount();
        if (minesLeft < 0) minesLeft = 0; // so that there is no negative number

        // Always update the text string each frame
        std::ostringstream oss;
        oss << std::setw(3) << std::setfill('0') << minesLeft;
        minesLeftText.setString(oss.str());


        sf::FloatRect textBounds = minesLeftText.getLocalBounds();
        minesLeftText.setOrigin(textBounds.left + textBounds.width, textBounds.top + textBounds.height / 2.0f);


        window.draw(minesLeftText);

        // timer
        std::ostringstream timerSS;
        timerSS << std::setw(3) << std::setfill('0') << elapsedSeconds;
        timerText.setString(timerSS.str());
        window.draw(timerText);

        if (difficultyButton.getGlobalBounds().contains(mouseWorld)) {
            difficultyButton.setFillColor(getBrightnessAdjustedColor(220.f, 220.f, 220.f, currentSettings.brightness));
        }
        else {
            difficultyButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));
        }

        if (exitButton.getGlobalBounds().contains(mouseWorld)) {
            exitButton.setFillColor(getBrightnessAdjustedColor(220.f, 80.f, 80.f, currentSettings.brightness));  // brighter red on hover
            exitText.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));          // maybe white text on hover
        }
        else {
            exitButton.setFillColor(getBrightnessAdjustedColor(180.f, 50.f, 50.f, currentSettings.brightness));  // normal darker red
            exitText.setFillColor(sf::Color::Black);          // normal text color
        }

        window.draw(difficultyButton);
        window.draw(difficultyText);
        window.draw(exitButton);
        window.draw(exitText);

        // Draw popup if open
        if (difficultyMenuOpen) {
            window.draw(popupBg);        // draw background first
            window.draw(closeButton);
            window.draw(closeText);

            // Hover effect for options[1] to options[4]
            for (size_t i = 1; i <= 4; i++) {
                if (options[i].box.getGlobalBounds().contains(mouseWorld)) {
                    options[i].box.setFillColor(getBrightnessAdjustedColor(180.f, 180.f, 250.f, currentSettings.brightness));  // Hover color
                }
                else {
                    options[i].box.setFillColor(getBrightnessAdjustedColor(220.f, 220.f, 220.f, currentSettings.brightness));  // Normal color
                }
            }

            // Hover effect for "X" button
            if (closeButton.getGlobalBounds().contains(mouseWorld)) {
                closeButton.setFillColor(getBrightnessAdjustedColor(220.f, 80.f, 80.f, currentSettings.brightness));  // Hover red
            }
            else {
                closeButton.setFillColor(getBrightnessAdjustedColor(180.f, 50.f, 50.f, currentSettings.brightness));  // Normal red
            }

            // Draw difficulty options boxes and text
            for (const auto& opt : options) {
                window.draw(opt.box);
                window.draw(opt.nameText);
                window.draw(opt.widthText);
                window.draw(opt.heightText);
                window.draw(opt.minesText);
            }

            // Draw input boxes and texts (if focused)
            // Always show input fields when the difficulty menu is open
            {
                if (inputFocus != 0) {
                    window.draw(confirmButton);
                    window.draw(confirmText);
                }

                // Update input text strings
                inputWidthText.setString(inputWidthStr.empty() ? "Width" : inputWidthStr);
                inputHeightText.setString(inputHeightStr.empty() ? "Height" : inputHeightStr);
                inputMinesText.setString(inputMinesStr.empty() ? "Mines" : inputMinesStr);

                auto centerTextInBox = [](sf::Text& text, const sf::RectangleShape& box) {
                    sf::FloatRect bounds = text.getLocalBounds();
                    text.setOrigin(0.f, bounds.top + bounds.height / 2.f);
                    text.setPosition(box.getPosition().x + 5.f, box.getPosition().y + box.getSize().y / 2.f);
                    };

                centerTextInBox(inputWidthText, customWidthBox);
                centerTextInBox(inputHeightText, customHeightBox);
                centerTextInBox(inputMinesText, customMinesBox);

                window.draw(customWidthBox);
                window.draw(inputWidthText);
                window.draw(customHeightBox);
                window.draw(inputHeightText);
                window.draw(customMinesBox);
                window.draw(inputMinesText);
            }
            bool overAnyInputBox = difficultyMenuOpen && (
                customWidthBox.getGlobalBounds().contains(mouseWorld) ||
                customHeightBox.getGlobalBounds().contains(mouseWorld) ||
                customMinesBox.getGlobalBounds().contains(mouseWorld)
                );

            static sf::Cursor arrowCursor, textCursor;
            static bool cursorsLoaded = false;
            if (!cursorsLoaded) {
                arrowCursor.loadFromSystem(sf::Cursor::Arrow);
                textCursor.loadFromSystem(sf::Cursor::Text);
                cursorsLoaded = true;
            }

            window.setMouseCursor(overAnyInputBox ? textCursor : arrowCursor);
        }
        if (game.isGameOver()) {
            if (game.isWin()) {  // Check win condition
                endText.setString("WIN");
                endText.setFillColor(getBrightnessAdjustedColor(0.f, 0.f, 150.f, currentSettings.brightness));  // Dark blue
            }
            else {
                endText.setString("LOSE");
                endText.setFillColor(getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness));
            }
            // Center the text horizontally
            sf::FloatRect textBounds = endText.getLocalBounds();
            float xPos = restartButton.getPosition().x + restartButton.getSize().x / 2.f;

            endText.setOrigin(textBounds.left + textBounds.width / 2.f, textBounds.top + textBounds.height / 2.f);
            endText.setPosition(xPos, difficultyText.getPosition().y);

            window.draw(endText);
        }

        //cursor
        bool showCaret = caretClock.getElapsedTime().asSeconds() < 0.5f;

        auto drawCaret = [&](sf::Text& inputText) {
            if (!showCaret) return;

            sf::FloatRect bounds = inputText.getGlobalBounds();
            float caretX = bounds.left + bounds.width + 2.f; // just after the text
            float caretY = bounds.top;

            float caretHeight = game.getTileSize() * 0.36f;

            sf::RectangleShape caret(sf::Vector2f(1.f, caretHeight));
            caret.setFillColor(sf::Color::Black);
            caret.setPosition(caretX, caretY + (bounds.height - caretHeight) / 2.f);
            window.draw(caret);
            };


        // Only draw caret for focused box
        if (inputFocus == 1) drawCaret(inputWidthText);
        else if (inputFocus == 2) drawCaret(inputHeightText);
        else if (inputFocus == 3) drawCaret(inputMinesText);

        // Reset blinking cycle every 1s
        if (caretClock.getElapsedTime().asSeconds() > 1.f) {
            caretClock.restart();
        }

        if (shouldExitToMenu)
            return true;

        if (showErrorPopup) {
            float boxWidth = game.getTileSize() * 6;
            float boxHeight = game.getTileSize() * 2.5f;
            sf::Vector2f center(window.getSize().x / 2.f, window.getSize().y / 2.f);

            sf::RectangleShape popupBox(sf::Vector2f(boxWidth, boxHeight));
            popupBox.setOrigin(boxWidth / 2.f, boxHeight / 2.f);
            popupBox.setPosition(center);
            popupBox.setFillColor(getBrightnessAdjustedColor(250.f, 220.f, 220.f, currentSettings.brightness));
            popupBox.setOutlineColor(sf::Color::Black);
            popupBox.setOutlineThickness(2);

            sf::Text popupText;
            popupText.setFont(font);
            popupText.setCharacterSize(static_cast<unsigned int>(character_size * 0.7f));
            popupText.setFillColor(sf::Color::Black);
            popupText.setString(sf::String::fromUtf8(errorMessage.begin(), errorMessage.end()));
            sf::FloatRect textBounds = popupText.getLocalBounds();
            popupText.setOrigin(textBounds.left + textBounds.width / 2.f, textBounds.top + textBounds.height / 2.f);
            popupText.setPosition(center.x, center.y - game.getTileSize() * 0.4f);

            // Draw everything
            window.draw(popupBox);
            window.draw(popupText);

            // --- Small hint at bottom ---
            sf::Text hintText("Click to continue", font, static_cast<unsigned int>(character_size * 0.5f));
            hintText.setFillColor(getBrightnessAdjustedColor(80.f, 80.f, 80.f, currentSettings.brightness));  // Light gray
            sf::FloatRect hintBounds = hintText.getLocalBounds();
            hintText.setOrigin(hintBounds.left + hintBounds.width / 2.f, hintBounds.top + hintBounds.height / 2.f);
            hintText.setPosition(center.x, center.y + boxHeight / 2.f - game.getTileSize() * 0.35f);

            window.draw(hintText);
        }

        window.display();

    }
}

std::optional<bool> runRFRMode(
    sf::RenderWindow& window,
    MinesweeperGame& game,
    GameSettings& currentSettings,
    std::vector<DifficultyOption>& options,
    sf::Font& font,
    sf::RectangleShape& restartButton,
    sf::Text& restartText,
    sf::RectangleShape& difficultyButton,
    sf::Text& difficultyText,
    sf::Text& minesLeftText,
    sf::Text& timerText,
    sf::RectangleShape& popupBg,
    sf::RectangleShape& closeButton,
    sf::Text& closeText,
    sf::RectangleShape& customWidthBox,
    sf::RectangleShape& customHeightBox,
    sf::RectangleShape& customMinesBox,
    sf::RectangleShape& customLowTimeBox,
    sf::RectangleShape& customHighTimeBox,
    sf::RectangleShape& confirmButton,
    std::string& inputWidthStr,
    std::string& inputHeightStr,
    std::string& inputMinesStr,
    std::string& inputLowTimeStr,
    std::string& inputHighTimeStr,
    sf::Text& confirmText,
    sf::Text& endText,
    sf::Text& inputWidthText,
    sf::Text& inputHeightText,
    sf::Text& inputMinesText,
    sf::Text& inputLowTimeText,
    sf::Text& inputHighTimeText,
    sf::RectangleShape& exitButton,
    sf::Text& exitText
) {
    float character_size = game.getTileSize() * 0.6f;
    bool mouseheld = false;
    int pressedMouseIdx = -1;                  // which tile is pressed
    bool skipNextMouseRelease = false;
    bool restartbuttonpressed = false;
    std::unordered_set<int> dropPressedTiles;  // Tiles to visually "drop" when spacebar is held
    sf::Mouse::Button Heldbutton;              // which mouse button is held
    bool spacebarHeld = false;                 // Track if spacebar is currently held
    int spacebarPressedIdx = -1;               // -1 means no press active
    bool difficultyMenuOpen = false;
    int inputFocus = 0;                        // 0=none, 1=width, 2=height, 3=mines
    float flagRadius = game.getTileSize() * 0.25f;
    bool shouldExitToMenu = false;
    bool showErrorPopup = false;
    std::string errorMessage = "";
    int t1 = 5;
    int t2 = 20;
    GameDifficulty currentDifficulty = GameDifficulty::Easy;

    int r = 255, g = 0, b = 0;
    int phase = 0;
    sf::Clock colorClock;

    sf::Clock timerClock;
    int elapsedSeconds = 0;
    bool timerStarted = false;

    sf::Clock caretClock;

    // === RFR Specific ===
    sf::Clock rfrClock;
    float nextFlagRemovalTime = 0.f;

    std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<float> removalDist;

    auto openDifficultyMenu = [&]() {
        difficultyMenuOpen = true;
        mouseheld = false;
        pressedMouseIdx = -1;
        };

    auto closeDifficultyMenu = [&]() {
        difficultyMenuOpen = false;
        inputFocus = 0;
        mouseheld = false;
        pressedMouseIdx = -1;
        skipNextMouseRelease = true;
        };

    auto resetGame = [&](GameDifficulty difficulty, int low, int high) {
        game.reset();
        elapsedSeconds = 0;
        timerStarted = false;
        timerClock.restart();
        rfrClock.restart();

        switch (currentDifficulty) {
        case GameDifficulty::Easy:
            removalDist = std::uniform_real_distribution<float>(2.f, 5.f);
            break;
        case GameDifficulty::Medium:
            removalDist = std::uniform_real_distribution<float>(5.f, 10.f);
            break;
        case GameDifficulty::Hard:
            removalDist = std::uniform_real_distribution<float>(4.f, 8.f);
            break;
        case GameDifficulty::Custom:
            removalDist = std::uniform_real_distribution<float>(static_cast<float>(low), static_cast<float>(high));
            break;
        }

        nextFlagRemovalTime = removalDist(rng);
        };

    resetGame(currentDifficulty, t1, t2);
    game.initialize(9, 9, 10, game.getTileSize(), 2.75f);
    window.create(sf::VideoMode(
        game.getWidth()* game.getTileSize(),
        game.getHeight()* game.getTileSize() + game.getTileSize() * game.getTopBarRatio()
    ), "Minesweeper");
    // Update Restart Button Position
    restartButton.setPosition(
        (window.getSize().x - restartButton.getSize().x) / 2.0f,
        restartButton.getPosition().y
    );

    // Update Restart Text Centering
    sf::FloatRect textBounds = restartText.getLocalBounds();
    restartText.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
    restartText.setPosition(
        restartButton.getPosition().x + restartButton.getSize().x / 2.0f,
        restartButton.getPosition().y + restartButton.getSize().y / 2.0f
    );

    // Update Mines Left Text Position
    minesLeftText.setPosition(
        window.getSize().x - game.getTileSize() * 0.1f,
        minesLeftText.getPosition().y
    );

    // Update EXIT Button Position
    exitButton.setPosition(
        window.getSize().x - exitButton.getSize().x,
        exitButton.getPosition().y
    );

    // Update EXIT Text Centering
    exitText.setPosition(
        exitButton.getPosition().x + exitButton.getSize().x / 2.0f,
        exitButton.getPosition().y + exitButton.getSize().y / 2.0f
    );

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                return std::nullopt;
            }

            // ---------------------- Restart Button ----------------------
            if (showErrorPopup && event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mousePosF = window.mapPixelToCoords({ event.mouseButton.x, event.mouseButton.y });
                bool isOverRestart = restartButton.getGlobalBounds().contains(mousePosF);
                bool isOverPopup = difficultyMenuOpen && popupBg.getGlobalBounds().contains(mousePosF);

                if (isOverRestart && !isOverPopup) {
                    restartbuttonpressed = true;  // Only respond if uncovered part is clicked
                }
            }

            if (event.type == sf::Event::MouseButtonReleased) {
                if (restartbuttonpressed) {
                    sf::Vector2f mousePosF = window.mapPixelToCoords({ event.mouseButton.x, event.mouseButton.y });
                    if (restartButton.getGlobalBounds().contains(mousePosF)) {
                        resetGame(currentDifficulty, t1, t2);

                        // Close the difficulty menu if it's open
                        if (difficultyMenuOpen) {
                            closeDifficultyMenu();
                        }
                    }
                    restartbuttonpressed = false;
                    continue;
                }
            }
            // Always check if error popup is showing, and ONLY allow clicking OK
            if (showErrorPopup && event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {

                showErrorPopup = false;  // Dismiss popup on any left click

                // BLOCK all other interactions
                continue;
            }
            // Handle difficulty button click to open menu
            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mousePosF = window.mapPixelToCoords({ event.mouseButton.x, event.mouseButton.y });

                if (exitButton.getGlobalBounds().contains(mousePosF)) {
                    shouldExitToMenu = true;
                    break;  // Break inner pollEvent
                }

                if (difficultyButton.getGlobalBounds().contains(mousePosF)) {
                    if (difficultyMenuOpen) {
                        closeDifficultyMenu();  // Close if already open
                    }
                    else {
                        openDifficultyMenu();   // Open if not open
                    }
                    continue; // Prevent further processing of this click
                }

                if (difficultyMenuOpen) {
                    // Close button "X"
                    if (closeButton.getGlobalBounds().contains(mousePosF)) {
                        closeDifficultyMenu();
                        continue;
                    }

                    // Click on difficulty options (except custom)
                    for (size_t i = 1; i < options.size() - 1; i++) {
                        if (options[i].box.getGlobalBounds().contains(mousePosF)) {
                            // Update global difficulty values via setters or initializer
                            game.initialize(options[i].getWidth(), options[i].getHeight(), options[i].getMines(), game.getTileSize(), game.getTopBarRatio());

                            // Resize the window here!
                            window.create(sf::VideoMode(game.getWidth() * game.getTileSize(), game.getHeight() * game.getTileSize() + game.getTileSize() * game.getTopBarRatio()), "Minesweeper");

                            // Update Restart Button Position
                            restartButton.setPosition(
                                (window.getSize().x - restartButton.getSize().x) / 2.0f,
                                restartButton.getPosition().y
                            );

                            // Update Restart Text Centering
                            sf::FloatRect textBounds = restartText.getLocalBounds();
                            restartText.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
                            restartText.setPosition(
                                restartButton.getPosition().x + restartButton.getSize().x / 2.0f,
                                restartButton.getPosition().y + restartButton.getSize().y / 2.0f
                            );

                            // Update Mines Left Text Position
                            minesLeftText.setPosition(
                                window.getSize().x - game.getTileSize() * 0.1f,
                                minesLeftText.getPosition().y
                            );

                            // Update EXIT Button Position
                            exitButton.setPosition(
                                window.getSize().x - exitButton.getSize().x,
                                exitButton.getPosition().y
                            );

                            // Update EXIT Text Centering
                            exitText.setPosition(
                                exitButton.getPosition().x + exitButton.getSize().x / 2.0f,
                                exitButton.getPosition().y + exitButton.getSize().y / 2.0f
                            );

                            currentDifficulty = options[i].getType();
                            resetGame(currentDifficulty, t1, t2);

                            closeDifficultyMenu();

                            //Prevent accidental tile clicks after menu interaction
                            mouseheld = false;
                            pressedMouseIdx = -1;
                        }
                    }

                    // Click on custom difficulty box to focus inputs
                    if (options.back().box.getGlobalBounds().contains(mousePosF)) {
                        inputFocus = 1; // focus on width input by default
                    }

                    // Click on input boxes to focus
                    if (customWidthBox.getGlobalBounds().contains(mousePosF)) inputFocus = 1;
                    else if (customHeightBox.getGlobalBounds().contains(mousePosF)) inputFocus = 2;
                    else if (customMinesBox.getGlobalBounds().contains(mousePosF)) inputFocus = 3;
                    else if (customLowTimeBox.getGlobalBounds().contains(mousePosF)) inputFocus = 4;
                    else if (customHighTimeBox.getGlobalBounds().contains(mousePosF)) inputFocus = 5;

                    // Click on confirm button
                    if (inputFocus != 0 && confirmButton.getGlobalBounds().contains(mousePosF)) {
                        // Validate inputs
                        if (inputWidthStr.empty() || inputHeightStr.empty() || inputMinesStr.empty()) {
                            errorMessage = "Please fill all fields.";
                            showErrorPopup = true;
                            continue;
                        }

                        // Try to convert strings to integers safely
                        int w = 0, h = 0, m = 0;
                        try {
                            w = std::stoi(inputWidthStr);
                            h = std::stoi(inputHeightStr);
                            m = std::stoi(inputMinesStr);
                            t1 = std::stoi(inputLowTimeStr);
                            t2 = std::stoi(inputHighTimeStr);
                        }
                        catch (std::exception& e) {
                            errorMessage = "Invalid input!\nPlease enter valid numbers.";
                            showErrorPopup = true;
                            continue;
                        }

                        // Check the ranges
                        if (w < MINESWEEPER_MIN_WIDTH || h < MINESWEEPER_MIN_HEIGHT) {
                            errorMessage = "Width must be ≥ " + std::to_string(MINESWEEPER_MIN_WIDTH) +
                                ",\nHeight must be ≥ " + std::to_string(MINESWEEPER_MIN_HEIGHT) + ".";
                            showErrorPopup = true;
                            continue;
                        }

                        if (w > MINESWEEPER_MAX_WIDTH || h > MINESWEEPER_MAX_HEIGHT) {
                            errorMessage = "Width must be \u2264 " + std::to_string(MINESWEEPER_MAX_WIDTH) +
                                ",\nHeight must be \u2264 " + std::to_string(MINESWEEPER_MAX_HEIGHT) + ".";
                            showErrorPopup = true;
                            continue;
                        }

                        if (m <= 0 || m >= w * h) {
                            errorMessage = "Invalid mine number!";
                            showErrorPopup = true;
                            continue;
                        }

                        if (t1 <= 0 || t2 <= 0) {
                            errorMessage = "Time values must be > 0.";
                            showErrorPopup = true;
                            continue;
                        }

                        if (t2 < t1) {
                            errorMessage = "Upper time must be\n≥ lower time.";
                            showErrorPopup = true;
                            continue;
                        }

                        if (t1 > 999 || t2 > 999) {
                            errorMessage = "Time values must be < 1000.";
                            showErrorPopup = true;
                            continue;
                        }
                        
                        // Apply new settings via initialize
                        game.initialize(w, h, m, game.getTileSize(), game.getTopBarRatio());

                        // Resize the window
                        window.create(sf::VideoMode(game.getWidth() * game.getTileSize(), game.getHeight() * game.getTileSize() + game.getTileSize() * game.getTopBarRatio()), "Minesweeper");

                        // Update Restart Button Position
                        restartButton.setPosition(
                            (window.getSize().x - restartButton.getSize().x) / 2.0f,
                            restartButton.getPosition().y
                        );

                        // Update Restart Text Centering
                        sf::FloatRect textBounds = restartText.getLocalBounds();
                        restartText.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
                        restartText.setPosition(
                            restartButton.getPosition().x + restartButton.getSize().x / 2.0f,
                            restartButton.getPosition().y + restartButton.getSize().y / 2.0f
                        );

                        // Update Mines Left Text Position
                        minesLeftText.setPosition(
                            window.getSize().x - game.getTileSize() * 0.1f,
                            minesLeftText.getPosition().y
                        );

                        // Update EXIT Button Position
                        exitButton.setPosition(
                            window.getSize().x - exitButton.getSize().x,
                            exitButton.getPosition().y
                        );

                        // Update EXIT Text Centering
                        exitText.setPosition(
                            exitButton.getPosition().x + exitButton.getSize().x / 2.0f,
                            exitButton.getPosition().y + exitButton.getSize().y / 2.0f
                        );

                        currentDifficulty = GameDifficulty::Custom;
                        resetGame(currentDifficulty, t1, t2);
                        closeDifficultyMenu();
                        continue;
                    }

                    // Do not check restart button if click is inside the popup
                    if (popupBg.getGlobalBounds().contains(mousePosF)) {
                        continue; // Click is consumed by popup
                    }
                }
                // Handle restart button (only if not blocked by popup UI)
                if (restartButton.getGlobalBounds().contains(mousePosF)) {
                    restartbuttonpressed = true;
                    continue;
                }

            }

            // Handle typing for custom inputs
            if (difficultyMenuOpen && event.type == sf::Event::TextEntered) {
                if (inputFocus != 0) {
                    if (event.text.unicode >= '0' && event.text.unicode <= '9') {
                        if (inputFocus == 1) inputWidthStr += static_cast<char>(event.text.unicode);
                        else if (inputFocus == 2) inputHeightStr += static_cast<char>(event.text.unicode);
                        else if (inputFocus == 3) inputMinesStr += static_cast<char>(event.text.unicode);
                        else if (inputFocus == 4) inputLowTimeStr += static_cast<char>(event.text.unicode);
                        else if (inputFocus == 5) inputHighTimeStr += static_cast<char>(event.text.unicode);
                    }
                    else if (event.text.unicode == 8) { // Backspace
                        if (inputFocus == 1 && !inputWidthStr.empty()) inputWidthStr.pop_back();
                        else if (inputFocus == 2 && !inputHeightStr.empty()) inputHeightStr.pop_back();
                        else if (inputFocus == 3 && !inputMinesStr.empty()) inputMinesStr.pop_back();
                        else if (inputFocus == 4 && !inputLowTimeStr.empty()) inputLowTimeStr.pop_back();
                        else if (inputFocus == 5 && !inputHighTimeStr.empty()) inputHighTimeStr.pop_back();
                    }
                }
            }

            // ---------------------- Mouse Tile Click ----------------------
            handleMouseTileClick(event, game, window, mouseheld, pressedMouseIdx, Heldbutton, skipNextMouseRelease, difficultyMenuOpen, dropPressedTiles, timerStarted, 0, 0);

            // ---------------------- Spacebar Hold & Release ----------------------
            handleSpacebarHoldRelease(event, game, spacebarHeld, spacebarPressedIdx, dropPressedTiles, window, 0, 0);

        }

        // === Random Flag Removal Logic ===
        if (!game.isGameOver()) {
            if (rfrClock.getElapsedTime().asSeconds() >= nextFlagRemovalTime && !game.isGameOver()) {
                std::vector<int> flaggedTiles;
                for (int i = 0; i < game.getBoardSize(); ++i) {
                    if (game.isFlagged(i)) {
                        flaggedTiles.push_back(i);
                    }
                }

                if (!flaggedTiles.empty()) {
                    std::uniform_int_distribution<int> pickDist(0, flaggedTiles.size() - 1);
                    int idx = flaggedTiles[pickDist(rng)];
                    game.toggleFlag(idx);  // remove one flag
                }
                else {
                    // === NO FLAGS => Instant Lose ===
                    game.revealAll();  // optional: reveal everything
                    game.setGameOver(true);  // or however your game ends
                }

                nextFlagRemovalTime = removalDist(rng);
                rfrClock.restart();
            }

        }

        // === Color Cycle ===
        if (colorClock.getElapsedTime().asMilliseconds() > 16) {
            switch (phase) {
            case 0: g += 5; if (g >= 255) { g = 255; phase = 1; } break;
            case 1: r -= 5; if (r <= 0) { r = 0;   phase = 2; } break;
            case 2: b += 5; if (b >= 255) { b = 255; phase = 3; } break;
            case 3: g -= 5; if (g <= 0) { g = 0;   phase = 4; } break;
            case 4: r += 5; if (r >= 255) { r = 255; phase = 5; } break;
            case 5: b -= 5; if (b <= 0) { b = 0;   phase = 0; } break;
            }
            colorClock.restart();
        }
        sf::Color animatedColor = getBrightnessAdjustedColor(r, g, b, currentSettings.brightness);

        if (timerStarted && !game.isGameOver()) {
            if (timerClock.getElapsedTime().asSeconds() >= 1.f) {
                if (elapsedSeconds < 999) {
                    elapsedSeconds++;
                }
                timerClock.restart();
            }
        }

        // ==== DRAWING ====
        window.clear(sf::Color::Black);

        // Draw top bar background with lighter RGB cycling color (flags color but lighter)
        sf::RectangleShape topBarBackground(sf::Vector2f(window.getSize().x, game.getTileSize()* game.getTopBarRatio())); // height a bit more than restart button area
        topBarBackground.setPosition(0, 0);
        topBarBackground.setFillColor(getBrightnessAdjustedColor(130.f, 200.f, 160.f, currentSettings.brightness));

        window.draw(topBarBackground);

        // Get mouse pos in world coordinates
        sf::Vector2i mousePixel = sf::Mouse::getPosition(window);
        sf::Vector2f mouseWorld = window.mapPixelToCoords(mousePixel);

        // Compute which tile the mouse is over
        int hoverIdx = -1;  // Default to no hover

        // Only allow hover if mouse is NOT on the restart button
        if (!difficultyMenuOpen && !restartButton.getGlobalBounds().contains(mouseWorld)) {
            float tileAreaBottom = game.getTileSize() * game.getTopBarRatio() + game.getTileSize() * game.getHeight();

            if (mouseWorld.y >= game.getTileSize() * game.getTopBarRatio() && mouseWorld.y < tileAreaBottom &&
                mouseWorld.x >= 0 && mouseWorld.x < game.getWidth() * game.getTileSize()) {

                int mouseTileX = static_cast<int>(mouseWorld.x) / game.getTileSize();
                int mouseTileY = (static_cast<int>(mouseWorld.y - game.getTileSize() * game.getTopBarRatio())) / game.getTileSize();
                hoverIdx = mouseTileY * game.getWidth() + mouseTileX;  // 0-based index
            }
        }

        sf::Color redColor = getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness);
        sf::Color safeColor = getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness);
        sf::Color concaveColor = getBrightnessAdjustedColor(60.f, 60.f, 60.f, currentSettings.brightness);
        sf::Color hoverColor = getBrightnessAdjustedColor(140.f, 140.f, 140.f, currentSettings.brightness);
        sf::Color normalHiddenColor = getBrightnessAdjustedColor(100.f, 100.f, 100.f, currentSettings.brightness);

        //loop through every cell
        for (int i = 0; i < game.getBoardSize(); i++) {
            int x = (i % game.getWidth()) * game.getTileSize();
            int y = (i / game.getWidth()) * game.getTileSize() + game.getTileSize() * game.getTopBarRatio();

            sf::RectangleShape tile(sf::Vector2f(game.getTileSize() - 2, game.getTileSize() - 2));
            tile.setPosition(x + 1, y + 1);

            if (game.isRevealed(i)) {
                if (game.getCellValue(i) == -1) {
                    tile.setFillColor(redColor);
                }
                else {
                    tile.setFillColor(safeColor);  // Revealed safe
                }
            }
            else {
                // check for spacebar drop effect
                if (dropPressedTiles.count(i)) {
                    tile.setFillColor(concaveColor);  // Darker concave effect
                    tile.setOutlineThickness(0);
                }
                // check for mouse press concave effect
                else if (mouseheld && pressedMouseIdx == i) {
                    tile.setFillColor(concaveColor);  // Darker concave effect
                    tile.setOutlineThickness(0);
                }
                // hover effect (only if no press is happening)
                else if (!mouseheld && !spacebarHeld && i == hoverIdx) {
                    tile.setFillColor(hoverColor);  // Hover effect
                    tile.setOutlineColor(safeColor);
                    tile.setOutlineThickness(1.5f);
                }
                else {
                    tile.setFillColor(normalHiddenColor);  // Normal hidden
                    tile.setOutlineThickness(0);
                }
            }

            window.draw(tile);

            if (game.isFlagged(i) && !game.isRevealed(i)) {
                // ---- Draw flag pole ----
                float poleWidth = game.getTileSize() * 0.06f;
                float poleHeight = game.getTileSize() * 0.75f;

                sf::RectangleShape pole(sf::Vector2f(poleWidth, poleHeight));
                pole.setFillColor(animatedColor);  // dark grey pole

                float centerX = x + game.getTileSize() / 2.0f;
                float centerY = y + game.getTileSize() / 2.0f;

                pole.setOrigin(poleWidth / 2.f, poleHeight / 2.f);
                pole.setPosition(centerX - flagRadius * 0.5f, centerY);

                window.draw(pole);

                // ---- Draw triangle flag at the TOP of the pole ----
                sf::CircleShape triangle(flagRadius, 3);
                triangle.setFillColor(animatedColor);

                triangle.setOrigin(flagRadius, flagRadius);

                // Adjust triangle to be at the top of the pole
                float triangleX = centerX + flagRadius * 0.3f;
                float triangleY = centerY - poleHeight / 2.f + flagRadius;  // Near the top of the pole

                triangle.setPosition(triangleX, triangleY);
                triangle.setRotation(90);  // Rotate to point right

                window.draw(triangle);
            }

            if (game.isRevealed(i) && game.getCellValue(i) > 0) {
                sf::Text text;
                text.setFont(font);
                text.setString(std::to_string(game.getCellValue(i)));
                text.setCharacterSize(character_size);
                text.setFillColor(getNumberColor(game.getCellValue(i), currentSettings.brightness));
                sf::FloatRect textBounds = text.getLocalBounds();
                text.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
                text.setPosition(x + game.getTileSize() / 2.0f, y + game.getTileSize() / 2.0f);
                window.draw(text);
            }
        }


        // Hover effect of restart button
        bool isHoverRestart = restartButton.getGlobalBounds().contains(mouseWorld)
            && (!difficultyMenuOpen || !popupBg.getGlobalBounds().contains(mouseWorld));
        // Draw restart button with convex/concave effect
        if (restartbuttonpressed && isHoverRestart) {
            // Pressed (concave)
            restartButton.setFillColor(getBrightnessAdjustedColor(180.f, 180.f, 180.f, currentSettings.brightness));
            restartButton.setOutlineColor(getBrightnessAdjustedColor(70.f, 70.f, 70.f, currentSettings.brightness));
            restartButton.setOutlineThickness(2);

            // Draw "shadow" by drawing extra rects on top-left dark, bottom-right light for pressed effect
        }
        else if (isHoverRestart) {
            // Hover (convex highlight)
            restartButton.setFillColor(getBrightnessAdjustedColor(220.f, 220.f, 220.f, currentSettings.brightness));
            restartButton.setOutlineColor(getBrightnessAdjustedColor(100.f, 100.f, 100.f, currentSettings.brightness));
            restartButton.setOutlineThickness(2);
        }
        else {
            // Normal (convex)
            restartButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));
            restartButton.setOutlineColor(getBrightnessAdjustedColor(150.f, 150.f, 150.f, currentSettings.brightness));
            restartButton.setOutlineThickness(2);
        }

        window.draw(restartButton);
        window.draw(restartText);

        int minesLeft = game.getMineCount() - game.getFlagCount();
        if (minesLeft < 0) minesLeft = 0; // so that there is no negative number

        // Always update the text string each frame
        std::ostringstream oss;
        oss << std::setw(3) << std::setfill('0') << minesLeft;
        minesLeftText.setString(oss.str());


        sf::FloatRect textBounds = minesLeftText.getLocalBounds();
        minesLeftText.setOrigin(textBounds.left + textBounds.width, textBounds.top + textBounds.height / 2.0f);


        window.draw(minesLeftText);

        // timer
        std::ostringstream timerSS;
        timerSS << std::setw(3) << std::setfill('0') << elapsedSeconds;
        timerText.setString(timerSS.str());
        window.draw(timerText);

        if (difficultyButton.getGlobalBounds().contains(mouseWorld)) {
            difficultyButton.setFillColor(getBrightnessAdjustedColor(220.f, 220.f, 220.f, currentSettings.brightness));
        }
        else {
            difficultyButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));
        }

        if (exitButton.getGlobalBounds().contains(mouseWorld)) {
            exitButton.setFillColor(getBrightnessAdjustedColor(220.f, 80.f, 80.f, currentSettings.brightness));  // brighter red on hover
            exitText.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));          // maybe white text on hover
        }
        else {
            exitButton.setFillColor(getBrightnessAdjustedColor(180.f, 50.f, 50.f, currentSettings.brightness));  // normal darker red
            exitText.setFillColor(sf::Color::Black);          // normal text color
        }

        window.draw(difficultyButton);
        window.draw(difficultyText);
        window.draw(exitButton);
        window.draw(exitText);

        // Draw popup if open
        if (difficultyMenuOpen) {
            window.draw(popupBg);        // draw background first
            window.draw(closeButton);
            window.draw(closeText);

            // Hover effect for options[1] to options[4]
            for (size_t i = 1; i <= 4; i++) {
                if (options[i].box.getGlobalBounds().contains(mouseWorld)) {
                    options[i].box.setFillColor(getBrightnessAdjustedColor(180.f, 180.f, 250.f, currentSettings.brightness));  // Hover color
                }
                else {
                    options[i].box.setFillColor(getBrightnessAdjustedColor(220.f, 220.f, 220.f, currentSettings.brightness));  // Normal color
                }
            }

            // Hover effect for "X" button
            if (closeButton.getGlobalBounds().contains(mouseWorld)) {
                closeButton.setFillColor(getBrightnessAdjustedColor(220.f, 80.f, 80.f, currentSettings.brightness));  // Hover red
            }
            else {
                closeButton.setFillColor(getBrightnessAdjustedColor(180.f, 50.f, 50.f, currentSettings.brightness));  // Normal red
            }

            // Draw difficulty options boxes and text
            for (const auto& opt : options) {
                window.draw(opt.box);
                window.draw(opt.nameText);
                window.draw(opt.widthText);
                window.draw(opt.heightText);
                window.draw(opt.minesText);
            }

            // Draw input boxes and texts (if focused)
            // Always show input fields when the difficulty menu is open
            {
                if (inputFocus != 0) {
                    window.draw(confirmButton);
                    window.draw(confirmText);
                }

                // Update input text strings
                inputWidthText.setString(inputWidthStr.empty() ? "Width" : inputWidthStr);
                inputHeightText.setString(inputHeightStr.empty() ? "Height" : inputHeightStr);
                inputMinesText.setString(inputMinesStr.empty() ? "Mines" : inputMinesStr);
                inputLowTimeText.setString(inputLowTimeStr.empty() ? "Low Time" : inputLowTimeStr);
                inputHighTimeText.setString(inputHighTimeStr.empty() ? "High Time" : inputHighTimeStr);

                auto centerTextInBox = [](sf::Text& text, const sf::RectangleShape& box) {
                    sf::FloatRect bounds = text.getLocalBounds();
                    text.setOrigin(0.f, bounds.top + bounds.height / 2.f);
                    text.setPosition(box.getPosition().x + 5.f, box.getPosition().y + box.getSize().y / 2.f);
                    };

                centerTextInBox(inputWidthText, customWidthBox);
                centerTextInBox(inputHeightText, customHeightBox);
                centerTextInBox(inputMinesText, customMinesBox);
                centerTextInBox(inputLowTimeText, customLowTimeBox);
                centerTextInBox(inputHighTimeText, customHighTimeBox);

                window.draw(customWidthBox);
                window.draw(inputWidthText);
                window.draw(customHeightBox);
                window.draw(inputHeightText);
                window.draw(customMinesBox);
                window.draw(inputMinesText);
                window.draw(customLowTimeBox);
                window.draw(inputLowTimeText);
                window.draw(customHighTimeBox);
                window.draw(inputHighTimeText);
            }
            bool overAnyInputBox = difficultyMenuOpen && (
                customWidthBox.getGlobalBounds().contains(mouseWorld) ||
                customHeightBox.getGlobalBounds().contains(mouseWorld) ||
                customMinesBox.getGlobalBounds().contains(mouseWorld) ||
                customLowTimeBox.getGlobalBounds().contains(mouseWorld) ||
                customHighTimeBox.getGlobalBounds().contains(mouseWorld)
                );

            static sf::Cursor arrowCursor, textCursor;
            static bool cursorsLoaded = false;
            if (!cursorsLoaded) {
                arrowCursor.loadFromSystem(sf::Cursor::Arrow);
                textCursor.loadFromSystem(sf::Cursor::Text);
                cursorsLoaded = true;
            }

            window.setMouseCursor(overAnyInputBox ? textCursor : arrowCursor);


        }
        if (game.isGameOver()) {
            if (game.isWin()) {  // Check win condition
                endText.setString("WIN");
                endText.setFillColor(getBrightnessAdjustedColor(0.f, 0.f, 150.f, currentSettings.brightness));  // Dark blue
            }
            else {
                endText.setString("LOSE");
                endText.setFillColor(getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness));
            }
            // Center the text horizontally
            sf::FloatRect textBounds = endText.getLocalBounds();
            float xPos = restartButton.getPosition().x + restartButton.getSize().x / 2.f;

            endText.setOrigin(textBounds.left + textBounds.width / 2.f, textBounds.top + textBounds.height / 2.f);
            endText.setPosition(xPos, difficultyText.getPosition().y);

            window.draw(endText);
        }

        //cursor
        bool showCaret = caretClock.getElapsedTime().asSeconds() < 0.5f;

        auto drawCaret = [&](sf::Text& inputText) {
            if (!showCaret) return;

            sf::FloatRect bounds = inputText.getGlobalBounds();
            float caretX = bounds.left + bounds.width + 2.f; // just after the text
            float caretY = bounds.top;

            float caretHeight = game.getTileSize() * 0.36f;

            sf::RectangleShape caret(sf::Vector2f(1.f, caretHeight));
            caret.setFillColor(sf::Color::Black);
            caret.setPosition(caretX, caretY + (bounds.height - caretHeight) / 2.f);
            window.draw(caret);
            };


        // Only draw caret for focused box
        if (inputFocus == 1) drawCaret(inputWidthText);
        else if (inputFocus == 2) drawCaret(inputHeightText);
        else if (inputFocus == 3) drawCaret(inputMinesText);
        else if (inputFocus == 4) drawCaret(inputLowTimeText);
        else if (inputFocus == 5) drawCaret(inputHighTimeText);

        // Reset blinking cycle every 1s
        if (caretClock.getElapsedTime().asSeconds() > 1.f) {
            caretClock.restart();
        }

        if (shouldExitToMenu)
            return true;

        if (showErrorPopup) {
            float boxWidth = game.getTileSize() * 6;
            float boxHeight = game.getTileSize() * 2.5f;
            sf::Vector2f center(window.getSize().x / 2.f, window.getSize().y / 2.f);

            sf::RectangleShape popupBox(sf::Vector2f(boxWidth, boxHeight));
            popupBox.setOrigin(boxWidth / 2.f, boxHeight / 2.f);
            popupBox.setPosition(center);
            popupBox.setFillColor(getBrightnessAdjustedColor(250.f, 220.f, 220.f, currentSettings.brightness));
            popupBox.setOutlineColor(sf::Color::Black);
            popupBox.setOutlineThickness(2);

            sf::Text popupText;
            popupText.setFont(font);
            popupText.setCharacterSize(static_cast<unsigned int>(character_size * 0.7f));
            popupText.setFillColor(sf::Color::Black);
            popupText.setString(sf::String::fromUtf8(errorMessage.begin(), errorMessage.end()));
            sf::FloatRect textBounds = popupText.getLocalBounds();
            popupText.setOrigin(textBounds.left + textBounds.width / 2.f, textBounds.top + textBounds.height / 2.f);
            popupText.setPosition(center.x, center.y - game.getTileSize() * 0.4f);

            // Draw everything
            window.draw(popupBox);
            window.draw(popupText);

            // --- Small hint at bottom ---
            sf::Text hintText("Click to continue", font, static_cast<unsigned int>(character_size * 0.5f));
            hintText.setFillColor(getBrightnessAdjustedColor(80.f, 80.f, 80.f, currentSettings.brightness));  // Light gray
            sf::FloatRect hintBounds = hintText.getLocalBounds();
            hintText.setOrigin(hintBounds.left + hintBounds.width / 2.f, hintBounds.top + hintBounds.height / 2.f);
            hintText.setPosition(center.x, center.y + boxHeight / 2.f - game.getTileSize() * 0.35f);

            window.draw(hintText);
        }
        window.display();
    }
}

std::optional<bool> runRFRMode2(
    sf::RenderWindow& window,
    MinesweeperGame& game,
    GameSettings& currentSettings,
    std::vector<DifficultyOption>& options,
    sf::Font& font,
    sf::RectangleShape& restartButton,
    sf::Text& restartText,
    sf::RectangleShape& difficultyButton,
    sf::Text& difficultyText,
    sf::Text& minesLeftText,
    sf::Text& timerText,
    sf::RectangleShape& popupBg,
    sf::RectangleShape& closeButton,
    sf::Text& closeText,
    sf::RectangleShape& customWidthBox,
    sf::RectangleShape& customHeightBox,
    sf::RectangleShape& customMinesBox,
    sf::RectangleShape& customLowTimeBox,
    sf::RectangleShape& customHighTimeBox,
    sf::RectangleShape& confirmButton,
    std::string& inputWidthStr,
    std::string& inputHeightStr,
    std::string& inputMinesStr,
    std::string& inputLowTimeStr,
    std::string& inputHighTimeStr,
    sf::Text& confirmText,
    sf::Text& endText,
    sf::Text& inputWidthText,
    sf::Text& inputHeightText,
    sf::Text& inputMinesText,
    sf::Text& inputLowTimeText,
    sf::Text& inputHighTimeText,
    sf::RectangleShape& exitButton,
    sf::Text& exitText
) {
    float character_size = game.getTileSize() * 0.6f;
    bool skipNextMouseRelease = false;
    std::unordered_set<int> dropPressedTiles;  // Tiles to visually "drop" when spacebar is held
    sf::Mouse::Button Heldbutton;              // which mouse button is held
    bool difficultyMenuOpen = false;
    int inputFocus = 0;                        // 0=none, 1=width, 2=height, 3=mines
    float flagRadius = game.getTileSize() * 0.25f;
    bool shouldExitToMenu = false;
    bool showErrorPopup = false;
    bool spacebarHeld = false;
    bool mouseheld = false;
    std::string errorMessage = "";
    int t1 = 5;
    int t2 = 20;
    GameDifficulty currentDifficulty = GameDifficulty::Easy;

    int r = 255, g = 0, b = 0;
    int phase = 0;
    sf::Clock colorClock;

    sf::Clock timerClock;
    int elapsedSeconds = 0;
    bool timerStarted = false;

    sf::Clock caretClock;

    // === RFR Specific ===
    sf::Clock rfrClock;
    float nextFlagRemovalTime = 0.f;

    std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<float> removalDist;

    auto openDifficultyMenu = [&]() {
        difficultyMenuOpen = true;
        mouseheld = false;
        spacebarHeld = false;
        };

    auto closeDifficultyMenu = [&]() {
        difficultyMenuOpen = false;
        inputFocus = 0;
        mouseheld = false;
        spacebarHeld = false;
        skipNextMouseRelease = true;
        };

    auto resetGame = [&](GameDifficulty difficulty, int low, int high) {
        game.reset();
        elapsedSeconds = 0;
        timerStarted = false;
        mouseheld = false;
        spacebarHeld = false;
        timerClock.restart();
        rfrClock.restart();

        switch (currentDifficulty) {
        case GameDifficulty::Easy:
            removalDist = std::uniform_real_distribution<float>(2.f, 5.f);
            break;
        case GameDifficulty::Medium:
            removalDist = std::uniform_real_distribution<float>(5.f, 10.f);
            break;
        case GameDifficulty::Hard:
            removalDist = std::uniform_real_distribution<float>(4.f, 8.f);
            break;
        case GameDifficulty::Custom:
            removalDist = std::uniform_real_distribution<float>(static_cast<float>(low), static_cast<float>(high));
            break;
        }

        nextFlagRemovalTime = removalDist(rng);
        };

    resetGame(currentDifficulty, t1, t2);
    game.initialize(9, 9, 10, game.getTileSize(), 2.75f);
    window.create(sf::VideoMode(
        game.getWidth() * game.getTileSize(),
        game.getHeight() * game.getTileSize() + game.getTileSize() * game.getTopBarRatio()
    ), "Minesweeper");
    // Update Restart Button Position
    restartButton.setPosition(
        (window.getSize().x - restartButton.getSize().x) / 2.0f,
        restartButton.getPosition().y
    );

    // Update Restart Text Centering
    sf::FloatRect textBounds = restartText.getLocalBounds();
    restartText.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
    restartText.setPosition(
        restartButton.getPosition().x + restartButton.getSize().x / 2.0f,
        restartButton.getPosition().y + restartButton.getSize().y / 2.0f
    );

    // Update Mines Left Text Position
    minesLeftText.setPosition(
        window.getSize().x - game.getTileSize() * 0.1f,
        minesLeftText.getPosition().y
    );

    // Update EXIT Button Position
    exitButton.setPosition(
        window.getSize().x - exitButton.getSize().x,
        exitButton.getPosition().y
    );

    // Update EXIT Text Centering
    exitText.setPosition(
        exitButton.getPosition().x + exitButton.getSize().x / 2.0f,
        exitButton.getPosition().y + exitButton.getSize().y / 2.0f
    );

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                return std::nullopt;
            }

            // ---------------------- Restart Button ----------------------
            if (showErrorPopup && event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mousePosF = window.mapPixelToCoords({ event.mouseButton.x, event.mouseButton.y });
                bool isOverRestart = restartButton.getGlobalBounds().contains(mousePosF);
                bool isOverPopup = difficultyMenuOpen && popupBg.getGlobalBounds().contains(mousePosF);

                if (isOverRestart && !isOverPopup) {
                    resetGame(currentDifficulty, t1, t2);

                    // Close the difficulty menu if it's open
                    if (difficultyMenuOpen) {
                        closeDifficultyMenu();
                    }
                    continue;
                }
            }

            // Always check if error popup is showing, and ONLY allow clicking OK
            if (showErrorPopup && event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {

                showErrorPopup = false;  // Dismiss popup on any left click

                // BLOCK all other interactions
                continue;
            }
            // Handle difficulty button click to open menu
            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mousePosF = window.mapPixelToCoords({ event.mouseButton.x, event.mouseButton.y });

                if (exitButton.getGlobalBounds().contains(mousePosF)) {
                    shouldExitToMenu = true;
                    break;  // Break inner pollEvent
                }

                if (difficultyButton.getGlobalBounds().contains(mousePosF)) {
                    if (difficultyMenuOpen) {
                        closeDifficultyMenu();  // Close if already open
                    }
                    else {
                        openDifficultyMenu();   // Open if not open
                    }
                    continue; // Prevent further processing of this click
                }

                if (difficultyMenuOpen) {
                    // Close button "X"
                    if (closeButton.getGlobalBounds().contains(mousePosF)) {
                        closeDifficultyMenu();
                        continue;
                    }

                    // Click on difficulty options (except custom)
                    for (size_t i = 1; i < options.size() - 1; i++) {
                        if (options[i].box.getGlobalBounds().contains(mousePosF)) {
                            // Update global difficulty values via setters or initializer
                            game.initialize(options[i].getWidth(), options[i].getHeight(), options[i].getMines(), game.getTileSize(), game.getTopBarRatio());

                            // Resize the window here!
                            window.create(sf::VideoMode(game.getWidth() * game.getTileSize(), game.getHeight() * game.getTileSize() + game.getTileSize() * game.getTopBarRatio()), "Minesweeper");

                            // Update Restart Button Position
                            restartButton.setPosition(
                                (window.getSize().x - restartButton.getSize().x) / 2.0f,
                                restartButton.getPosition().y
                            );

                            // Update Restart Text Centering
                            sf::FloatRect textBounds = restartText.getLocalBounds();
                            restartText.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
                            restartText.setPosition(
                                restartButton.getPosition().x + restartButton.getSize().x / 2.0f,
                                restartButton.getPosition().y + restartButton.getSize().y / 2.0f
                            );

                            // Update Mines Left Text Position
                            minesLeftText.setPosition(
                                window.getSize().x - game.getTileSize() * 0.1f,
                                minesLeftText.getPosition().y
                            );

                            // Update EXIT Button Position
                            exitButton.setPosition(
                                window.getSize().x - exitButton.getSize().x,
                                exitButton.getPosition().y
                            );

                            // Update EXIT Text Centering
                            exitText.setPosition(
                                exitButton.getPosition().x + exitButton.getSize().x / 2.0f,
                                exitButton.getPosition().y + exitButton.getSize().y / 2.0f
                            );

                            currentDifficulty = options[i].getType();
                            resetGame(currentDifficulty, t1, t2);

                            closeDifficultyMenu();
                        }
                    }

                    // Click on custom difficulty box to focus inputs
                    if (options.back().box.getGlobalBounds().contains(mousePosF)) {
                        inputFocus = 1; // focus on width input by default
                    }

                    // Click on input boxes to focus
                    if (customWidthBox.getGlobalBounds().contains(mousePosF)) inputFocus = 1;
                    else if (customHeightBox.getGlobalBounds().contains(mousePosF)) inputFocus = 2;
                    else if (customMinesBox.getGlobalBounds().contains(mousePosF)) inputFocus = 3;
                    else if (customLowTimeBox.getGlobalBounds().contains(mousePosF)) inputFocus = 4;
                    else if (customHighTimeBox.getGlobalBounds().contains(mousePosF)) inputFocus = 5;

                    // Click on confirm button
                    if (inputFocus != 0 && confirmButton.getGlobalBounds().contains(mousePosF)) {
                        // Validate inputs
                        if (inputWidthStr.empty() || inputHeightStr.empty() || inputMinesStr.empty()) {
                            errorMessage = "Please fill all fields.";
                            showErrorPopup = true;
                            continue;
                        }

                        // Try to convert strings to integers safely
                        int w = 0, h = 0, m = 0;
                        try {
                            w = std::stoi(inputWidthStr);
                            h = std::stoi(inputHeightStr);
                            m = std::stoi(inputMinesStr);
                            t1 = std::stoi(inputLowTimeStr);
                            t2 = std::stoi(inputHighTimeStr);
                        }
                        catch (std::exception& e) {
                            errorMessage = "Invalid input!\nPlease enter valid numbers.";
                            showErrorPopup = true;
                            continue;
                        }

                        // Check the ranges
                        if (w < MINESWEEPER_MIN_WIDTH || h < MINESWEEPER_MIN_HEIGHT) {
                            errorMessage = "Width must be ≥ " + std::to_string(MINESWEEPER_MIN_WIDTH) +
                                ",\nHeight must be ≥ " + std::to_string(MINESWEEPER_MIN_HEIGHT) + ".";
                            showErrorPopup = true;
                            continue;
                        }

                        if (w > MINESWEEPER_MAX_WIDTH || h > MINESWEEPER_MAX_HEIGHT) {
                            errorMessage = "Width must be \u2264 " + std::to_string(MINESWEEPER_MAX_WIDTH) +
                                ",\nHeight must be \u2264 " + std::to_string(MINESWEEPER_MAX_HEIGHT) + ".";
                            showErrorPopup = true;
                            continue;
                        }

                        if (m <= 0 || m >= w * h) {
                            errorMessage = "Invalid mine number!";
                            showErrorPopup = true;
                            continue;
                        }

                        if (t1 <= 0 || t2 <= 0) {
                            errorMessage = "Time values must be > 0.";
                            showErrorPopup = true;
                            continue;
                        }

                        if (t2 < t1) {
                            errorMessage = "Upper time must be\n≥ lower time.";
                            showErrorPopup = true;
                            continue;
                        }

                        if (t1 > 999 || t2 > 999) {
                            errorMessage = "Time values must be < 1000.";
                            showErrorPopup = true;
                            continue;
                        }

                        // Apply new settings via initialize
                        game.initialize(w, h, m, game.getTileSize(), game.getTopBarRatio());

                        // Resize the window
                        window.create(sf::VideoMode(game.getWidth() * game.getTileSize(), game.getHeight() * game.getTileSize() + game.getTileSize() * game.getTopBarRatio()), "Minesweeper");

                        // Update Restart Button Position
                        restartButton.setPosition(
                            (window.getSize().x - restartButton.getSize().x) / 2.0f,
                            restartButton.getPosition().y
                        );

                        // Update Restart Text Centering
                        sf::FloatRect textBounds = restartText.getLocalBounds();
                        restartText.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
                        restartText.setPosition(
                            restartButton.getPosition().x + restartButton.getSize().x / 2.0f,
                            restartButton.getPosition().y + restartButton.getSize().y / 2.0f
                        );

                        // Update Mines Left Text Position
                        minesLeftText.setPosition(
                            window.getSize().x - game.getTileSize() * 0.1f,
                            minesLeftText.getPosition().y
                        );

                        // Update EXIT Button Position
                        exitButton.setPosition(
                            window.getSize().x - exitButton.getSize().x,
                            exitButton.getPosition().y
                        );

                        // Update EXIT Text Centering
                        exitText.setPosition(
                            exitButton.getPosition().x + exitButton.getSize().x / 2.0f,
                            exitButton.getPosition().y + exitButton.getSize().y / 2.0f
                        );

                        currentDifficulty = GameDifficulty::Custom;
                        resetGame(currentDifficulty, t1, t2);
                        closeDifficultyMenu();
                        continue;
                    }

                    // Do not check restart button if click is inside the popup
                    if (popupBg.getGlobalBounds().contains(mousePosF)) {
                        continue; // Click is consumed by popup
                    }
                }
                // Handle restart button (only if not blocked by popup UI)
                if (restartButton.getGlobalBounds().contains(mousePosF)) {
                    resetGame(currentDifficulty, t1, t2);

                    // Close the difficulty menu if it's open
                    if (difficultyMenuOpen) {
                        closeDifficultyMenu();
                    }
                    continue;
                }

            }

            // Handle typing for custom inputs
            if (difficultyMenuOpen && event.type == sf::Event::TextEntered) {
                if (inputFocus != 0) {
                    if (event.text.unicode >= '0' && event.text.unicode <= '9') {
                        if (inputFocus == 1) inputWidthStr += static_cast<char>(event.text.unicode);
                        else if (inputFocus == 2) inputHeightStr += static_cast<char>(event.text.unicode);
                        else if (inputFocus == 3) inputMinesStr += static_cast<char>(event.text.unicode);
                        else if (inputFocus == 4) inputLowTimeStr += static_cast<char>(event.text.unicode);
                        else if (inputFocus == 5) inputHighTimeStr += static_cast<char>(event.text.unicode);
                    }
                    else if (event.text.unicode == 8) { // Backspace
                        if (inputFocus == 1 && !inputWidthStr.empty()) inputWidthStr.pop_back();
                        else if (inputFocus == 2 && !inputHeightStr.empty()) inputHeightStr.pop_back();
                        else if (inputFocus == 3 && !inputMinesStr.empty()) inputMinesStr.pop_back();
                        else if (inputFocus == 4 && !inputLowTimeStr.empty()) inputLowTimeStr.pop_back();
                        else if (inputFocus == 5 && !inputHighTimeStr.empty()) inputHighTimeStr.pop_back();
                    }
                }
            }

            // ---------------------- Mouse Tile Click ----------------------
            handleMouseTileClick2(event, game, window, mouseheld, Heldbutton, skipNextMouseRelease, difficultyMenuOpen, dropPressedTiles, timerStarted, 0, 0);

            // ---------------------- Spacebar Hold & Release ----------------------
            handleSpacebarHoldRelease2(event, game, spacebarHeld, dropPressedTiles, window, 0, 0);

        }

        // === Random Flag Removal Logic ===
        if (!game.isGameOver()) {
            if (rfrClock.getElapsedTime().asSeconds() >= nextFlagRemovalTime && !game.isGameOver()) {
                std::vector<int> flaggedTiles;
                for (int i = 0; i < game.getBoardSize(); ++i) {
                    if (game.isFlagged(i)) {
                        flaggedTiles.push_back(i);
                    }
                }

                if (!flaggedTiles.empty()) {
                    std::uniform_int_distribution<int> pickDist(0, flaggedTiles.size() - 1);
                    int idx = flaggedTiles[pickDist(rng)];
                    game.toggleFlag(idx);  // remove one flag
                }
                else {
                    // === NO FLAGS => Instant Lose ===
                    game.revealAll();  // optional: reveal everything
                    game.setGameOver(true);  // or however your game ends
                }

                nextFlagRemovalTime = removalDist(rng);
                rfrClock.restart();
            }

        }

        // === Color Cycle ===
        if (colorClock.getElapsedTime().asMilliseconds() > 16) {
            switch (phase) {
            case 0: g += 5; if (g >= 255) { g = 255; phase = 1; } break;
            case 1: r -= 5; if (r <= 0) { r = 0;   phase = 2; } break;
            case 2: b += 5; if (b >= 255) { b = 255; phase = 3; } break;
            case 3: g -= 5; if (g <= 0) { g = 0;   phase = 4; } break;
            case 4: r += 5; if (r >= 255) { r = 255; phase = 5; } break;
            case 5: b -= 5; if (b <= 0) { b = 0;   phase = 0; } break;
            }
            colorClock.restart();
        }
        sf::Color animatedColor = getBrightnessAdjustedColor(r, g, b, currentSettings.brightness);


        if (timerStarted && !game.isGameOver()) {
            if (timerClock.getElapsedTime().asSeconds() >= 1.f) {
                if (elapsedSeconds < 999) {
                    elapsedSeconds++;
                }
                timerClock.restart();
            }
        }

        // ==== DRAWING ====
        window.clear(sf::Color::Black);

        // Draw top bar background with lighter RGB cycling color (flags color but lighter)
        sf::RectangleShape topBarBackground(sf::Vector2f(window.getSize().x, game.getTileSize() * game.getTopBarRatio())); // height a bit more than restart button area
        topBarBackground.setPosition(0, 0);
        topBarBackground.setFillColor(getBrightnessAdjustedColor(130.f, 200.f, 160.f, currentSettings.brightness));

        window.draw(topBarBackground);

        // Get mouse pos in world coordinates
        sf::Vector2i mousePixel = sf::Mouse::getPosition(window);
        sf::Vector2f mouseWorld = window.mapPixelToCoords(mousePixel);

        // Compute which tile the mouse is over
        int hoverIdx = -1;  // Default to no hover

        // Only allow hover if mouse is NOT on the restart button
        if (!difficultyMenuOpen && !restartButton.getGlobalBounds().contains(mouseWorld)) {
            float tileAreaBottom = game.getTileSize() * game.getTopBarRatio() + game.getTileSize() * game.getHeight();

            if (mouseWorld.y >= game.getTileSize() * game.getTopBarRatio() && mouseWorld.y < tileAreaBottom &&
                mouseWorld.x >= 0 && mouseWorld.x < game.getWidth() * game.getTileSize()) {

                int mouseTileX = static_cast<int>(mouseWorld.x) / game.getTileSize();
                int mouseTileY = (static_cast<int>(mouseWorld.y - game.getTileSize() * game.getTopBarRatio())) / game.getTileSize();
                hoverIdx = mouseTileY * game.getWidth() + mouseTileX;  // 0-based index
            }
        }

        sf::Color redColor = getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness);
        sf::Color safeColor = getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness);
        sf::Color concaveColor = getBrightnessAdjustedColor(60.f, 60.f, 60.f, currentSettings.brightness);
        sf::Color hoverColor = getBrightnessAdjustedColor(140.f, 140.f, 140.f, currentSettings.brightness);
        sf::Color normalHiddenColor = getBrightnessAdjustedColor(100.f, 100.f, 100.f, currentSettings.brightness);

        //loop through every cell
        for (int i = 0; i < game.getBoardSize(); i++) {
            int x = (i % game.getWidth()) * game.getTileSize();
            int y = (i / game.getWidth()) * game.getTileSize() + game.getTileSize() * game.getTopBarRatio();

            sf::RectangleShape tile(sf::Vector2f(game.getTileSize() - 2, game.getTileSize() - 2));
            tile.setPosition(x + 1, y + 1);

            if (game.isRevealed(i)) {
                if (game.getCellValue(i) == -1) {
                    tile.setFillColor(redColor);
                }
                else {
                    tile.setFillColor(safeColor);  // Revealed safe
                }
            }
            else {
                // check for spacebar drop effect
                if (dropPressedTiles.count(i)) {
                    tile.setFillColor(concaveColor);  // Darker concave effect
                    tile.setOutlineThickness(0);
                }
                // hover effect (only if no press is happening)
                else if (!mouseheld && !spacebarHeld && i == hoverIdx) {
                    tile.setFillColor(hoverColor);  // Hover effect
                    tile.setOutlineColor(safeColor);
                    tile.setOutlineThickness(1.5f);
                }
                else {
                    tile.setFillColor(normalHiddenColor);  // Normal hidden
                    tile.setOutlineThickness(0);
                }
            }

            window.draw(tile);

            if (game.isFlagged(i) && !game.isRevealed(i)) {
                // ---- Draw flag pole ----
                float poleWidth = game.getTileSize() * 0.06f;
                float poleHeight = game.getTileSize() * 0.75f;

                sf::RectangleShape pole(sf::Vector2f(poleWidth, poleHeight));
                pole.setFillColor(animatedColor);  // dark grey pole

                float centerX = x + game.getTileSize() / 2.0f;
                float centerY = y + game.getTileSize() / 2.0f;

                pole.setOrigin(poleWidth / 2.f, poleHeight / 2.f);
                pole.setPosition(centerX - flagRadius * 0.5f, centerY);

                window.draw(pole);

                // ---- Draw triangle flag at the TOP of the pole ----
                sf::CircleShape triangle(flagRadius, 3);
                triangle.setFillColor(animatedColor);

                triangle.setOrigin(flagRadius, flagRadius);

                // Adjust triangle to be at the top of the pole
                float triangleX = centerX + flagRadius * 0.3f;
                float triangleY = centerY - poleHeight / 2.f + flagRadius;  // Near the top of the pole

                triangle.setPosition(triangleX, triangleY);
                triangle.setRotation(90);  // Rotate to point right

                window.draw(triangle);
            }

            if (game.isRevealed(i) && game.getCellValue(i) > 0) {
                sf::Text text;
                text.setFont(font);
                text.setString(std::to_string(game.getCellValue(i)));
                text.setCharacterSize(character_size);
                text.setFillColor(getNumberColor(game.getCellValue(i), currentSettings.brightness));
                sf::FloatRect textBounds = text.getLocalBounds();
                text.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
                text.setPosition(x + game.getTileSize() / 2.0f, y + game.getTileSize() / 2.0f);
                window.draw(text);
            }
        }


        // Hover effect of restart button
        bool isHoverRestart = restartButton.getGlobalBounds().contains(mouseWorld)
            && (!difficultyMenuOpen || !popupBg.getGlobalBounds().contains(mouseWorld));
        // Draw restart button with convex/concave effect
        if (isHoverRestart) {
            // Pressed (concave)
            restartButton.setFillColor(getBrightnessAdjustedColor(180.f, 180.f, 180.f, currentSettings.brightness));
            restartButton.setOutlineColor(getBrightnessAdjustedColor(70.f, 70.f, 70.f, currentSettings.brightness));
            restartButton.setOutlineThickness(2);

            // Draw "shadow" by drawing extra rects on top-left dark, bottom-right light for pressed effect
        }
        else if (isHoverRestart) {
            // Hover (convex highlight)
            restartButton.setFillColor(getBrightnessAdjustedColor(220.f, 220.f, 220.f, currentSettings.brightness));
            restartButton.setOutlineColor(getBrightnessAdjustedColor(100.f, 100.f, 100.f, currentSettings.brightness));
            restartButton.setOutlineThickness(2);
        }
        else {
            // Normal (convex)
            restartButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));
            restartButton.setOutlineColor(getBrightnessAdjustedColor(150.f, 150.f, 150.f, currentSettings.brightness));
            restartButton.setOutlineThickness(2);
        }

        window.draw(restartButton);
        window.draw(restartText);

        int minesLeft = game.getMineCount() - game.getFlagCount();
        if (minesLeft < 0) minesLeft = 0; // so that there is no negative number

        // Always update the text string each frame
        std::ostringstream oss;
        oss << std::setw(3) << std::setfill('0') << minesLeft;
        minesLeftText.setString(oss.str());


        sf::FloatRect textBounds = minesLeftText.getLocalBounds();
        minesLeftText.setOrigin(textBounds.left + textBounds.width, textBounds.top + textBounds.height / 2.0f);


        window.draw(minesLeftText);

        // timer
        std::ostringstream timerSS;
        timerSS << std::setw(3) << std::setfill('0') << elapsedSeconds;
        timerText.setString(timerSS.str());
        window.draw(timerText);

        if (difficultyButton.getGlobalBounds().contains(mouseWorld)) {
            difficultyButton.setFillColor(getBrightnessAdjustedColor(220.f, 220.f, 220.f, currentSettings.brightness));
        }
        else {
            difficultyButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));
        }

        if (exitButton.getGlobalBounds().contains(mouseWorld)) {
            exitButton.setFillColor(getBrightnessAdjustedColor(220.f, 80.f, 80.f, currentSettings.brightness));  // brighter red on hover
            exitText.setFillColor(getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness));          // maybe white text on hover
        }
        else {
            exitButton.setFillColor(getBrightnessAdjustedColor(180.f, 50.f, 50.f, currentSettings.brightness));  // normal darker red
            exitText.setFillColor(sf::Color::Black);          // normal text color
        }

        window.draw(difficultyButton);
        window.draw(difficultyText);
        window.draw(exitButton);
        window.draw(exitText);

        // Draw popup if open
        if (difficultyMenuOpen) {
            window.draw(popupBg);        // draw background first
            window.draw(closeButton);
            window.draw(closeText);

            // Hover effect for options[1] to options[4]
            for (size_t i = 1; i <= 4; i++) {
                if (options[i].box.getGlobalBounds().contains(mouseWorld)) {
                    options[i].box.setFillColor(getBrightnessAdjustedColor(180.f, 180.f, 250.f, currentSettings.brightness));  // Hover color
                }
                else {
                    options[i].box.setFillColor(getBrightnessAdjustedColor(220.f, 220.f, 220.f, currentSettings.brightness));  // Normal color
                }
            }

            // Hover effect for "X" button
            if (closeButton.getGlobalBounds().contains(mouseWorld)) {
                closeButton.setFillColor(getBrightnessAdjustedColor(220.f, 80.f, 80.f, currentSettings.brightness));  // Hover red
            }
            else {
                closeButton.setFillColor(getBrightnessAdjustedColor(180.f, 50.f, 50.f, currentSettings.brightness));  // Normal red
            }

            // Draw difficulty options boxes and text
            for (const auto& opt : options) {
                window.draw(opt.box);
                window.draw(opt.nameText);
                window.draw(opt.widthText);
                window.draw(opt.heightText);
                window.draw(opt.minesText);
            }

            // Draw input boxes and texts (if focused)
            // Always show input fields when the difficulty menu is open
            {
                if (inputFocus != 0) {
                    window.draw(confirmButton);
                    window.draw(confirmText);
                }

                // Update input text strings
                inputWidthText.setString(inputWidthStr.empty() ? "Width" : inputWidthStr);
                inputHeightText.setString(inputHeightStr.empty() ? "Height" : inputHeightStr);
                inputMinesText.setString(inputMinesStr.empty() ? "Mines" : inputMinesStr);
                inputLowTimeText.setString(inputLowTimeStr.empty() ? "Low Time" : inputLowTimeStr);
                inputHighTimeText.setString(inputHighTimeStr.empty() ? "High Time" : inputHighTimeStr);

                auto centerTextInBox = [](sf::Text& text, const sf::RectangleShape& box) {
                    sf::FloatRect bounds = text.getLocalBounds();
                    text.setOrigin(0.f, bounds.top + bounds.height / 2.f);
                    text.setPosition(box.getPosition().x + 5.f, box.getPosition().y + box.getSize().y / 2.f);
                    };

                centerTextInBox(inputWidthText, customWidthBox);
                centerTextInBox(inputHeightText, customHeightBox);
                centerTextInBox(inputMinesText, customMinesBox);
                centerTextInBox(inputLowTimeText, customLowTimeBox);
                centerTextInBox(inputHighTimeText, customHighTimeBox);

                window.draw(customWidthBox);
                window.draw(inputWidthText);
                window.draw(customHeightBox);
                window.draw(inputHeightText);
                window.draw(customMinesBox);
                window.draw(inputMinesText);
                window.draw(customLowTimeBox);
                window.draw(inputLowTimeText);
                window.draw(customHighTimeBox);
                window.draw(inputHighTimeText);
            }
            bool overAnyInputBox = difficultyMenuOpen && (
                customWidthBox.getGlobalBounds().contains(mouseWorld) ||
                customHeightBox.getGlobalBounds().contains(mouseWorld) ||
                customMinesBox.getGlobalBounds().contains(mouseWorld) ||
                customLowTimeBox.getGlobalBounds().contains(mouseWorld) ||
                customHighTimeBox.getGlobalBounds().contains(mouseWorld)
                );

            static sf::Cursor arrowCursor, textCursor;
            static bool cursorsLoaded = false;
            if (!cursorsLoaded) {
                arrowCursor.loadFromSystem(sf::Cursor::Arrow);
                textCursor.loadFromSystem(sf::Cursor::Text);
                cursorsLoaded = true;
            }

            window.setMouseCursor(overAnyInputBox ? textCursor : arrowCursor);


        }
        if (game.isGameOver()) {
            if (game.isWin()) {  // Check win condition
                endText.setString("WIN");
                endText.setFillColor(getBrightnessAdjustedColor(0.f, 0.f, 150.f, currentSettings.brightness));  // Dark blue
            }
            else {
                endText.setString("LOSE");
                endText.setFillColor(getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness));
            }
            // Center the text horizontally
            sf::FloatRect textBounds = endText.getLocalBounds();
            float xPos = restartButton.getPosition().x + restartButton.getSize().x / 2.f;

            endText.setOrigin(textBounds.left + textBounds.width / 2.f, textBounds.top + textBounds.height / 2.f);
            endText.setPosition(xPos, difficultyText.getPosition().y);

            window.draw(endText);
        }

        //cursor
        bool showCaret = caretClock.getElapsedTime().asSeconds() < 0.5f;

        auto drawCaret = [&](sf::Text& inputText) {
            if (!showCaret) return;

            sf::FloatRect bounds = inputText.getGlobalBounds();
            float caretX = bounds.left + bounds.width + 2.f; // just after the text
            float caretY = bounds.top;

            float caretHeight = game.getTileSize() * 0.36f;

            sf::RectangleShape caret(sf::Vector2f(1.f, caretHeight));
            caret.setFillColor(sf::Color::Black);
            caret.setPosition(caretX, caretY + (bounds.height - caretHeight) / 2.f);
            window.draw(caret);
            };


        // Only draw caret for focused box
        if (inputFocus == 1) drawCaret(inputWidthText);
        else if (inputFocus == 2) drawCaret(inputHeightText);
        else if (inputFocus == 3) drawCaret(inputMinesText);
        else if (inputFocus == 4) drawCaret(inputLowTimeText);
        else if (inputFocus == 5) drawCaret(inputHighTimeText);

        // Reset blinking cycle every 1s
        if (caretClock.getElapsedTime().asSeconds() > 1.f) {
            caretClock.restart();
        }

        if (shouldExitToMenu)
            return true;

        if (showErrorPopup) {
            float boxWidth = game.getTileSize() * 6;
            float boxHeight = game.getTileSize() * 2.5f;
            sf::Vector2f center(window.getSize().x / 2.f, window.getSize().y / 2.f);

            sf::RectangleShape popupBox(sf::Vector2f(boxWidth, boxHeight));
            popupBox.setOrigin(boxWidth / 2.f, boxHeight / 2.f);
            popupBox.setPosition(center);
            popupBox.setFillColor(getBrightnessAdjustedColor(250.f, 220.f, 220.f, currentSettings.brightness));
            popupBox.setOutlineColor(sf::Color::Black);
            popupBox.setOutlineThickness(2);

            sf::Text popupText;
            popupText.setFont(font);
            popupText.setCharacterSize(static_cast<unsigned int>(character_size * 0.7f));
            popupText.setFillColor(sf::Color::Black);
            popupText.setString(sf::String::fromUtf8(errorMessage.begin(), errorMessage.end()));
            sf::FloatRect textBounds = popupText.getLocalBounds();
            popupText.setOrigin(textBounds.left + textBounds.width / 2.f, textBounds.top + textBounds.height / 2.f);
            popupText.setPosition(center.x, center.y - game.getTileSize() * 0.4f);

            // Draw everything
            window.draw(popupBox);
            window.draw(popupText);

            // --- Small hint at bottom ---
            sf::Text hintText("Click to continue", font, static_cast<unsigned int>(character_size * 0.5f));
            hintText.setFillColor(getBrightnessAdjustedColor(80.f, 80.f, 80.f, currentSettings.brightness));  // Light gray
            sf::FloatRect hintBounds = hintText.getLocalBounds();
            hintText.setOrigin(hintBounds.left + hintBounds.width / 2.f, hintBounds.top + hintBounds.height / 2.f);
            hintText.setPosition(center.x, center.y + boxHeight / 2.f - game.getTileSize() * 0.35f);

            window.draw(hintText);
        }
        window.display();
    }
}

std::optional<bool> runHardcoreMode(
    sf::RenderWindow& window,
    MinesweeperGame& game,
    GameSettings& currentSettings,
    sf::Font& font,
    sf::Text& minesLeftText,
    sf::Text& endText,
    sf::RectangleShape& exitButton,
    sf::Text& exitText
) {
    float character_size = game.getTileSize() * 0.6f;
    bool mouseheld = false;
    int pressedMouseIdx = -1;                  // which tile is pressed
    bool skipNextMouseRelease = false;
    bool restartbuttonpressed = false;
    std::unordered_set<int> dropPressedTiles;  // Tiles to visually "drop" when spacebar is held
    sf::Mouse::Button Heldbutton;              // which mouse button is held
    bool spacebarHeld = false;                 // Track if spacebar is currently held
    int spacebarPressedIdx = -1;               // -1 means no press active
    int inputFocus = 0;                        // 0=none, 1=width, 2=height, 3=mines
    float flagRadius = game.getTileSize() * 0.25f;
    bool shouldExitToMenu = false;

    int r = 255, g = 0, b = 0;
    int phase = 0;
    sf::Clock colorClock;

    sf::Clock timerClock;
    int elapsedSeconds = 0;
    bool timerStarted = false;

    auto resetGame = [&]() {
        game.reset();
        elapsedSeconds = 0;
        timerStarted = false;
        timerClock.restart();
        };

    // === Hardcore Levels ===
    struct HardcoreLevel {
        int width, height, mines;
    };

    std::vector<HardcoreLevel> levels = {
        {2, 2, 3},
        {3, 3, 8},
        {4, 4, 15},
        {5, 5, 24},
        {6, 6, 35},
        {7, 7, 48},
        {8, 8, 63},
        {9, 9, 80},
        {10, 10, 99}
        // Add more levels if you want
    };

    int level = 0; // start from level 0 (2x2)
       

    while (window.isOpen()) {
        const auto& lvl = levels[std::clamp(level, 0, (int)levels.size() - 1)];

        game.initialize(lvl.width, lvl.height, lvl.mines, game.getTileSize(), game.getTopBarRatio());

        // Requested size
        unsigned int reqWidth = game.getWidth() * game.getTileSize();
        unsigned int reqHeight = game.getHeight() * game.getTileSize() + game.getTileSize() * game.getTopBarRatio();

        if (reqWidth < game.getTileSize() * 6.25)
            reqWidth = game.getTileSize() * 6.25;
        if (reqHeight < game.getTileSize() * 6.25)
            reqHeight = game.getTileSize() * 6.25;
        window.create(sf::VideoMode(reqWidth, reqHeight), "Hardcore Mode");

        int boardWidthPixels = game.getWidth() * game.getTileSize();
        int boardHeightPixels = game.getHeight() * game.getTileSize();

        int offsetX = (window.getSize().x - boardWidthPixels) / 2;
        int offsetY = window.getSize().y - boardHeightPixels - static_cast<int>(game.getTileSize() * 0.1f); // small margin from bottom

        // Update Mines Left Text Position
        minesLeftText.setPosition(
            window.getSize().x - game.getTileSize() * 0.1f,
            minesLeftText.getPosition().y
        );

        // Update EXIT Button Position
        exitButton.setPosition(
            window.getSize().x - exitButton.getSize().x,
            exitButton.getPosition().y
        );

        // Update EXIT Text Centering
        exitText.setPosition(
            exitButton.getPosition().x + exitButton.getSize().x / 2.0f,
            exitButton.getPosition().y + exitButton.getSize().y / 2.0f
        );

        resetGame();

        bool finishedRound = false;
        mouseheld = false;
        pressedMouseIdx = -1;
        Heldbutton = sf::Mouse::Left;
        skipNextMouseRelease = false;
        dropPressedTiles.clear();
        spacebarHeld = false;
        spacebarPressedIdx = -1;

        while (window.isOpen() && !finishedRound) {
            sf::Event event;

            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                    return std::nullopt;
                }



                // Handle difficulty button click to open menu
                if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                    sf::Vector2f mousePosF = window.mapPixelToCoords({ event.mouseButton.x, event.mouseButton.y });

                    if (exitButton.getGlobalBounds().contains(mousePosF)) {
                        shouldExitToMenu = true;
                        break;  // Break inner pollEvent
                    }

                }

  
                // ---------------------- Mouse Tile Click ----------------------
                handleMouseTileClick(event, game, window, mouseheld, pressedMouseIdx, Heldbutton, skipNextMouseRelease, false, dropPressedTiles, timerStarted, offsetX, offsetY);

                // ---------------------- Spacebar Hold & Release ----------------------
                handleSpacebarHoldRelease(event, game, spacebarHeld, spacebarPressedIdx, dropPressedTiles, window, offsetX, offsetY);

            }

            // ==== RGB FLAG COLOR ANIMATION ====
            if (colorClock.getElapsedTime().asMilliseconds() > 16) {
                switch (phase) {
                case 0: g += 5; if (g >= 255) { g = 255; phase = 1; } break;
                case 1: r -= 5; if (r <= 0) { r = 0;   phase = 2; } break;
                case 2: b += 5; if (b >= 255) { b = 255; phase = 3; } break;
                case 3: g -= 5; if (g <= 0) { g = 0;   phase = 4; } break;
                case 4: r += 5; if (r >= 255) { r = 255; phase = 5; } break;
                case 5: b -= 5; if (b <= 0) { b = 0;   phase = 0; } break;
                }
                colorClock.restart();
            }
            sf::Color animatedColor = getBrightnessAdjustedColor(r, g, b, currentSettings.brightness);

            // ==== DRAWING ====
            window.clear(getBrightnessAdjustedColor(130.f, 200.f, 160.f, currentSettings.brightness));

            // Draw top bar background with lighter RGB cycling color (flags color but lighter)
            sf::RectangleShape topBarBackground(sf::Vector2f(window.getSize().x, game.getTileSize() * game.getTopBarRatio())); // height a bit more than restart button area
            topBarBackground.setPosition(0, 0);
            topBarBackground.setFillColor(getBrightnessAdjustedColor(130.f, 200.f, 160.f, currentSettings.brightness));

            window.draw(topBarBackground);

            // Get mouse pos in world coordinates
            sf::Vector2i mousePixel = sf::Mouse::getPosition(window);
            sf::Vector2f mouseWorld = window.mapPixelToCoords(mousePixel);

            int hoverIdx = -1;

            // Adjust mouseWorld to local board space
            sf::Vector2f boardMouse = mouseWorld;
            boardMouse.x -= static_cast<float>(offsetX);
            boardMouse.y -= static_cast<float>(offsetY);


            if (boardMouse.x >= 0 && boardMouse.y >= 0 &&
                boardMouse.x < game.getWidth() * game.getTileSize() &&
                boardMouse.y < game.getHeight() * game.getTileSize()) {

                int mouseTileX = static_cast<int>(boardMouse.x) / game.getTileSize();
                int mouseTileY = static_cast<int>(boardMouse.y) / game.getTileSize();
                hoverIdx = mouseTileY * game.getWidth() + mouseTileX;
            }

            float tileSize = static_cast<float>(game.getTileSize());
            float padding = tileSize * 0.03f;

            sf::RectangleShape boardBackground;
            boardBackground.setSize(sf::Vector2f(
                game.getWidth() * tileSize + 2 * padding,
                game.getHeight() * tileSize + 2 * padding
            ));
            boardBackground.setFillColor(sf::Color::Black);
            boardBackground.setPosition(static_cast<float>(offsetX) - padding, static_cast<float>(offsetY) - padding);
            window.draw(boardBackground);

            sf::Color redColor = getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness);
            sf::Color safeColor = getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness);
            sf::Color concaveColor = getBrightnessAdjustedColor(60.f, 60.f, 60.f, currentSettings.brightness);
            sf::Color hoverColor = getBrightnessAdjustedColor(140.f, 140.f, 140.f, currentSettings.brightness);
            sf::Color normalHiddenColor = getBrightnessAdjustedColor(100.f, 100.f, 100.f, currentSettings.brightness);

            //loop through every cell
            for (int i = 0; i < game.getBoardSize(); i++) {
                int x = (i % game.getWidth()) * game.getTileSize() + offsetX;
                int y = (i / game.getWidth()) * game.getTileSize() + offsetY;

                sf::RectangleShape tile(sf::Vector2f(game.getTileSize() - 2, game.getTileSize() - 2));
                tile.setPosition(x + 1, y + 1);

                if (game.isRevealed(i)) {
                    if (game.getCellValue(i) == -1) {
                        tile.setFillColor(redColor);
                    }
                    else {
                        tile.setFillColor(safeColor);  // Revealed safe
                    }
                }
                else {
                    // check for spacebar drop effect
                    if (dropPressedTiles.count(i)) {
                        tile.setFillColor(concaveColor);  // Darker concave effect
                        tile.setOutlineThickness(0);
                    }
                    // check for mouse press concave effect
                    else if (mouseheld && pressedMouseIdx == i) {
                        tile.setFillColor(concaveColor);  // Darker concave effect
                        tile.setOutlineThickness(0);
                    }
                    // hover effect (only if no press is happening)
                    else if (!mouseheld && !spacebarHeld && i == hoverIdx) {
                        tile.setFillColor(hoverColor);  // Hover effect
                        tile.setOutlineColor(safeColor);
                        tile.setOutlineThickness(1.5f);
                    }
                    else {
                        tile.setFillColor(normalHiddenColor);  // Normal hidden
                        tile.setOutlineThickness(0);
                    }
                }

                window.draw(tile);

                if (game.isFlagged(i) && !game.isRevealed(i)) {
                    // ---- Draw flag pole ----
                    float poleWidth = game.getTileSize() * 0.06f;
                    float poleHeight = game.getTileSize() * 0.75f;

                    sf::RectangleShape pole(sf::Vector2f(poleWidth, poleHeight));
                    pole.setFillColor(animatedColor);  // dark grey pole

                    float centerX = x + game.getTileSize() / 2.0f;
                    float centerY = y + game.getTileSize() / 2.0f;

                    pole.setOrigin(poleWidth / 2.f, poleHeight / 2.f);
                    pole.setPosition(centerX - flagRadius * 0.5f, centerY);

                    window.draw(pole);

                    // ---- Draw triangle flag at the TOP of the pole ----
                    sf::CircleShape triangle(flagRadius, 3);
                    triangle.setFillColor(animatedColor);

                    triangle.setOrigin(flagRadius, flagRadius);

                    // Adjust triangle to be at the top of the pole
                    float triangleX = centerX + flagRadius * 0.3f;
                    float triangleY = centerY - poleHeight / 2.f + flagRadius;  // Near the top of the pole

                    triangle.setPosition(triangleX, triangleY);
                    triangle.setRotation(90);  // Rotate to point right

                    window.draw(triangle);
                }

                if (game.isRevealed(i) && game.getCellValue(i) > 0) {
                    sf::Text text;
                    text.setFont(font);
                    text.setString(std::to_string(game.getCellValue(i)));
                    text.setCharacterSize(character_size);
                    text.setFillColor(getNumberColor(game.getCellValue(i), currentSettings.brightness));
                    sf::FloatRect textBounds = text.getLocalBounds();
                    text.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
                    text.setPosition(x + game.getTileSize() / 2.0f, y + game.getTileSize() / 2.0f);
                    window.draw(text);
                }
            }


            int minesLeft = game.getMineCount() - game.getFlagCount();
            if (minesLeft < 0) minesLeft = 0; // so that there is no negative number

            // Always update the text string each frame
            std::ostringstream oss;
            oss << std::setw(3) << std::setfill('0') << minesLeft;
            minesLeftText.setString(oss.str());


            sf::FloatRect textBounds = minesLeftText.getLocalBounds();
            minesLeftText.setOrigin(textBounds.left + textBounds.width, textBounds.top + textBounds.height / 2.0f);


            window.draw(minesLeftText);

            if (exitButton.getGlobalBounds().contains(mouseWorld)) {
                exitButton.setFillColor(getBrightnessAdjustedColor(220.f, 80.f, 80.f, currentSettings.brightness));  // brighter red on hover
                exitText.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));          // maybe white text on hover
            }
            else {
                exitButton.setFillColor(getBrightnessAdjustedColor(180.f, 50.f, 50.f, currentSettings.brightness));  // normal darker red
                exitText.setFillColor(sf::Color::Black);          // normal text color
            }
            window.draw(exitButton);
            window.draw(exitText);

            if (game.isGameOver()) {
                finishedRound = true;
                if (game.isWin()) {  // Check win condition
                    endText.setString("WIN");
                    endText.setFillColor(getBrightnessAdjustedColor(0.f, 0.f, 150.f, currentSettings.brightness));  // Dark blue
                    level++;
                }
                else {
                    endText.setString("LOSE");
                    endText.setFillColor(getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness));
                    level = std::max(0, level - 1);
                }
                
                // Center the text horizontally
                sf::FloatRect textBounds = endText.getLocalBounds();

                endText.setOrigin(textBounds.left + textBounds.width / 2.f, textBounds.top + textBounds.height / 2.f);
                endText.setPosition(window.getSize().x / 2.f, exitText.getPosition().y);

                window.draw(endText);
                window.display();

                sf::Clock waitClock;
                while (waitClock.getElapsedTime().asSeconds() < 1.0f) {
                    sf::Event e;
                    while (window.pollEvent(e)) {
                        if (e.type == sf::Event::Closed) {
                            window.close();
                            return std::nullopt;
                        }

                        if (e.type == sf::Event::MouseButtonPressed) {
                            sf::Vector2f mousePosF = window.mapPixelToCoords({ e.mouseButton.x, e.mouseButton.y });
                            if (exitButton.getGlobalBounds().contains(mousePosF)) {
                                return true; // Immediate exit
                            }
                        }
                    }

                    // Optional: you can redraw during this wait if you want
                    sf::sleep(sf::milliseconds(10));
                }
                // Flush all remaining events after the sleep
                sf::Event flushEvent;
                while (window.pollEvent(flushEvent)) {
                    // Do nothing — this just clears the queue
                }
            }

            if (shouldExitToMenu)
                return true;

            window.display();
        }

    }
}

std::optional<bool> runHardcoreMode2(
    sf::RenderWindow& window,
    MinesweeperGame& game,
    GameSettings& currentSettings,
    sf::Font& font,
    sf::Text& minesLeftText,
    sf::Text& endText,
    sf::RectangleShape& exitButton,
    sf::Text& exitText
) {
    float character_size = game.getTileSize() * 0.6f;
    bool skipNextMouseRelease = false;
    std::unordered_set<int> dropPressedTiles;  // Tiles to visually "drop" when spacebar is held
    sf::Mouse::Button Heldbutton;              // which mouse button is held
    int inputFocus = 0;                        // 0=none, 1=width, 2=height, 3=mines
    float flagRadius = game.getTileSize() * 0.25f;
    bool shouldExitToMenu = false;
    bool mouseheld = false;
    bool spacebarHeld = false;

    int r = 255, g = 0, b = 0;
    int phase = 0;
    sf::Clock colorClock;

    sf::Clock timerClock;
    int elapsedSeconds = 0;
    bool timerStarted = false;

    auto resetGame = [&]() {
        game.reset();
        elapsedSeconds = 0;
        timerStarted = false;
        timerClock.restart();
        };

    // === Hardcore Levels ===
    struct HardcoreLevel {
        int width, height, mines;
    };

    std::vector<HardcoreLevel> levels = {
        {2, 2, 3},
        {3, 3, 8},
        {4, 4, 15},
        {5, 5, 24},
        {6, 6, 35},
        {7, 7, 48},
        {8, 8, 63},
        {9, 9, 80},
        {10, 10, 99}
        // Add more levels if you want
    };

    int level = 0; // start from level 0 (2x2)


    while (window.isOpen()) {
        const auto& lvl = levels[std::clamp(level, 0, (int)levels.size() - 1)];

        game.initialize(lvl.width, lvl.height, lvl.mines, game.getTileSize(), game.getTopBarRatio());

        // Requested size
        unsigned int reqWidth = game.getWidth() * game.getTileSize();
        unsigned int reqHeight = game.getHeight() * game.getTileSize() + game.getTileSize() * game.getTopBarRatio();

        if (reqWidth < game.getTileSize() * 6.25)
            reqWidth = game.getTileSize() * 6.25;
        if (reqHeight < game.getTileSize() * 6.25)
            reqHeight = game.getTileSize() * 6.25;
        window.create(sf::VideoMode(reqWidth, reqHeight), "Hardcore Mode");

        int boardWidthPixels = game.getWidth() * game.getTileSize();
        int boardHeightPixels = game.getHeight() * game.getTileSize();

        int offsetX = (window.getSize().x - boardWidthPixels) / 2;
        int offsetY = window.getSize().y - boardHeightPixels - static_cast<int>(game.getTileSize() * 0.1f); // small margin from bottom

        // Update Mines Left Text Position
        minesLeftText.setPosition(
            window.getSize().x - game.getTileSize() * 0.1f,
            minesLeftText.getPosition().y
        );

        // Update EXIT Button Position
        exitButton.setPosition(
            window.getSize().x - exitButton.getSize().x,
            exitButton.getPosition().y
        );

        // Update EXIT Text Centering
        exitText.setPosition(
            exitButton.getPosition().x + exitButton.getSize().x / 2.0f,
            exitButton.getPosition().y + exitButton.getSize().y / 2.0f
        );

        resetGame();

        bool finishedRound = false;
        mouseheld = false;
        Heldbutton = sf::Mouse::Left;
        skipNextMouseRelease = false;
        dropPressedTiles.clear();
        spacebarHeld = false;

        while (window.isOpen() && !finishedRound) {
            sf::Event event;

            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                    return std::nullopt;
                }



                // Handle difficulty button click to open menu
                if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                    sf::Vector2f mousePosF = window.mapPixelToCoords({ event.mouseButton.x, event.mouseButton.y });

                    if (exitButton.getGlobalBounds().contains(mousePosF)) {
                        shouldExitToMenu = true;
                        break;  // Break inner pollEvent
                    }

                }


                // ---------------------- Mouse Tile Click ----------------------
                handleMouseTileClick2(event, game, window, mouseheld, Heldbutton, skipNextMouseRelease, false, dropPressedTiles, timerStarted, offsetX, offsetY);

                // ---------------------- Spacebar Hold & Release ----------------------
                handleSpacebarHoldRelease2(event, game, spacebarHeld, dropPressedTiles, window, offsetX, offsetY);

            }

            // ==== RGB FLAG COLOR ANIMATION ====
            if (colorClock.getElapsedTime().asMilliseconds() > 16) {
                switch (phase) {
                case 0: g += 5; if (g >= 255) { g = 255; phase = 1; } break;
                case 1: r -= 5; if (r <= 0) { r = 0;   phase = 2; } break;
                case 2: b += 5; if (b >= 255) { b = 255; phase = 3; } break;
                case 3: g -= 5; if (g <= 0) { g = 0;   phase = 4; } break;
                case 4: r += 5; if (r >= 255) { r = 255; phase = 5; } break;
                case 5: b -= 5; if (b <= 0) { b = 0;   phase = 0; } break;
                }
                colorClock.restart();
            }
            sf::Color animatedColor = getBrightnessAdjustedColor(r, g, b, currentSettings.brightness);

            // ==== DRAWING ====
            window.clear(getBrightnessAdjustedColor(130.f, 200.f, 160.f, currentSettings.brightness));

            // Draw top bar background with lighter RGB cycling color (flags color but lighter)
            sf::RectangleShape topBarBackground(sf::Vector2f(window.getSize().x, game.getTileSize() * game.getTopBarRatio())); // height a bit more than restart button area
            topBarBackground.setPosition(0, 0);
            topBarBackground.setFillColor(getBrightnessAdjustedColor(130.f, 200.f, 160.f, currentSettings.brightness));

            window.draw(topBarBackground);

            // Get mouse pos in world coordinates
            sf::Vector2i mousePixel = sf::Mouse::getPosition(window);
            sf::Vector2f mouseWorld = window.mapPixelToCoords(mousePixel);

            int hoverIdx = -1;

            // Adjust mouseWorld to local board space
            sf::Vector2f boardMouse = mouseWorld;
            boardMouse.x -= static_cast<float>(offsetX);
            boardMouse.y -= static_cast<float>(offsetY);


            if (boardMouse.x >= 0 && boardMouse.y >= 0 &&
                boardMouse.x < game.getWidth() * game.getTileSize() &&
                boardMouse.y < game.getHeight() * game.getTileSize()) {

                int mouseTileX = static_cast<int>(boardMouse.x) / game.getTileSize();
                int mouseTileY = static_cast<int>(boardMouse.y) / game.getTileSize();
                hoverIdx = mouseTileY * game.getWidth() + mouseTileX;
            }

            float tileSize = static_cast<float>(game.getTileSize());
            float padding = tileSize * 0.03f;

            sf::RectangleShape boardBackground;
            boardBackground.setSize(sf::Vector2f(
                game.getWidth() * tileSize + 2 * padding,
                game.getHeight() * tileSize + 2 * padding
            ));
            boardBackground.setFillColor(sf::Color::Black);
            boardBackground.setPosition(static_cast<float>(offsetX) - padding, static_cast<float>(offsetY) - padding);
            window.draw(boardBackground);

            sf::Color redColor = getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness);
            sf::Color safeColor = getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness);
            sf::Color concaveColor = getBrightnessAdjustedColor(60.f, 60.f, 60.f, currentSettings.brightness);
            sf::Color hoverColor = getBrightnessAdjustedColor(140.f, 140.f, 140.f, currentSettings.brightness);
            sf::Color normalHiddenColor = getBrightnessAdjustedColor(100.f, 100.f, 100.f, currentSettings.brightness);

            //loop through every cell
            for (int i = 0; i < game.getBoardSize(); i++) {
                int x = (i % game.getWidth()) * game.getTileSize() + offsetX;
                int y = (i / game.getWidth()) * game.getTileSize() + offsetY;

                sf::RectangleShape tile(sf::Vector2f(game.getTileSize() - 2, game.getTileSize() - 2));
                tile.setPosition(x + 1, y + 1);

                if (game.isRevealed(i)) {
                    if (game.getCellValue(i) == -1) {
                        tile.setFillColor(redColor);
                    }
                    else {
                        tile.setFillColor(safeColor);  // Revealed safe
                    }
                }
                else {
                    // check for spacebar drop effect
                    if (dropPressedTiles.count(i)) {
                        tile.setFillColor(concaveColor);  // Darker concave effect
                        tile.setOutlineThickness(0);
                    }
                    // hover effect (only if no press is happening)
                    else if (!mouseheld && !spacebarHeld && i == hoverIdx) {
                        tile.setFillColor(hoverColor);  // Hover effect
                        tile.setOutlineColor(safeColor);
                        tile.setOutlineThickness(1.5f);
                    }
                    else {
                        tile.setFillColor(normalHiddenColor);  // Normal hidden
                        tile.setOutlineThickness(0);
                    }
                }

                window.draw(tile);

                if (game.isFlagged(i) && !game.isRevealed(i)) {
                    // ---- Draw flag pole ----
                    float poleWidth = game.getTileSize() * 0.06f;
                    float poleHeight = game.getTileSize() * 0.75f;

                    sf::RectangleShape pole(sf::Vector2f(poleWidth, poleHeight));
                    pole.setFillColor(animatedColor);  // dark grey pole

                    float centerX = x + game.getTileSize() / 2.0f;
                    float centerY = y + game.getTileSize() / 2.0f;

                    pole.setOrigin(poleWidth / 2.f, poleHeight / 2.f);
                    pole.setPosition(centerX - flagRadius * 0.5f, centerY);

                    window.draw(pole);

                    // ---- Draw triangle flag at the TOP of the pole ----
                    sf::CircleShape triangle(flagRadius, 3);
                    triangle.setFillColor(animatedColor);

                    triangle.setOrigin(flagRadius, flagRadius);

                    // Adjust triangle to be at the top of the pole
                    float triangleX = centerX + flagRadius * 0.3f;
                    float triangleY = centerY - poleHeight / 2.f + flagRadius;  // Near the top of the pole

                    triangle.setPosition(triangleX, triangleY);
                    triangle.setRotation(90);  // Rotate to point right

                    window.draw(triangle);
                }

                if (game.isRevealed(i) && game.getCellValue(i) > 0) {
                    sf::Text text;
                    text.setFont(font);
                    text.setString(std::to_string(game.getCellValue(i)));
                    text.setCharacterSize(character_size);
                    text.setFillColor(getNumberColor(game.getCellValue(i), currentSettings.brightness));
                    sf::FloatRect textBounds = text.getLocalBounds();
                    text.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
                    text.setPosition(x + game.getTileSize() / 2.0f, y + game.getTileSize() / 2.0f);
                    window.draw(text);
                }
            }


            int minesLeft = game.getMineCount() - game.getFlagCount();
            if (minesLeft < 0) minesLeft = 0; // so that there is no negative number

            // Always update the text string each frame
            std::ostringstream oss;
            oss << std::setw(3) << std::setfill('0') << minesLeft;
            minesLeftText.setString(oss.str());


            sf::FloatRect textBounds = minesLeftText.getLocalBounds();
            minesLeftText.setOrigin(textBounds.left + textBounds.width, textBounds.top + textBounds.height / 2.0f);


            window.draw(minesLeftText);

            if (exitButton.getGlobalBounds().contains(mouseWorld)) {
                exitButton.setFillColor(getBrightnessAdjustedColor(220.f, 80.f, 80.f, currentSettings.brightness));  // brighter red on hover
                exitText.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));          // maybe white text on hover
            }
            else {
                exitButton.setFillColor(getBrightnessAdjustedColor(180.f, 50.f, 50.f, currentSettings.brightness));  // normal darker red
                exitText.setFillColor(sf::Color::Black);          // normal text color
            }
            window.draw(exitButton);
            window.draw(exitText);

            if (game.isGameOver()) {
                finishedRound = true;
                if (game.isWin()) {  // Check win condition
                    endText.setString("WIN");
                    endText.setFillColor(getBrightnessAdjustedColor(0.f, 0.f, 150.f, currentSettings.brightness));  // Dark blue
                    level++;
                }
                else {
                    endText.setString("LOSE");
                    endText.setFillColor(getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness));
                    level = std::max(0, level - 1);
                }

                // Center the text horizontally
                sf::FloatRect textBounds = endText.getLocalBounds();

                endText.setOrigin(textBounds.left + textBounds.width / 2.f, textBounds.top + textBounds.height / 2.f);
                endText.setPosition(window.getSize().x / 2.f, exitText.getPosition().y);

                window.draw(endText);
                window.display();

                sf::Clock waitClock;
                while (waitClock.getElapsedTime().asSeconds() < 1.0f) {
                    sf::Event e;
                    while (window.pollEvent(e)) {
                        if (e.type == sf::Event::Closed) {
                            window.close();
                            return std::nullopt;
                        }

                        if (e.type == sf::Event::MouseButtonPressed) {
                            sf::Vector2f mousePosF = window.mapPixelToCoords({ e.mouseButton.x, e.mouseButton.y });
                            if (exitButton.getGlobalBounds().contains(mousePosF)) {
                                return true; // Immediate exit
                            }
                        }
                    }

                    // Optional: you can redraw during this wait if you want
                    sf::sleep(sf::milliseconds(10));
                }
                // Flush all remaining events after the sleep
                sf::Event flushEvent;
                while (window.pollEvent(flushEvent)) {
                    // Do nothing — this just clears the queue
                }
            }

            if (shouldExitToMenu)
                return true;

            window.display();
        }

    }
}