#include "gamemode.h"


std::string gameModeToString(GameMode mode) {
    switch (mode) {
    case GameMode::NORMAL: return "Normal";
    case GameMode::RFR: return "RFR";
    case GameMode::HARDCORE: return "Hardcore";
    default: return "Unknown";
    }
}

std::string gameModeDescription(GameMode mode) {
    switch (mode) {
    case GameMode::NORMAL: return "Classic Minesweeper.";
    case GameMode::RFR: return "Random Flag Remove.";
    case GameMode::HARDCORE: return "Hardcore Mode: No Flags Allowed.";
    default: return "";
    }
}

void intialFrontPage(
    sf::RenderWindow& window,
    sf::Font& font,
    MinesweeperGame& game,
    std::vector<sf::RectangleShape>& buttons,
    std::vector<sf::Text>& buttonTexts,
    sf::Text& title,
    sf::RectangleShape& settingsButton,
    sf::Text& settingsText,
    sf::CircleShape questionMarks[2],
    sf::Text questionTexts[2],
    GameSettings& currentSettings
) {
    window.create(sf::VideoMode(
        9 * game.getTileSize() + game.getTileSize() * 10.f,
        9 * game.getTileSize() + game.getTileSize() * game.getTopBarRatio()
    ), "Minesweeper");

    float tileSize = static_cast<float>(game.getTileSize());
    float characterSize = tileSize * 0.6f;
    float buttonWidth = tileSize * 5;
    float buttonHeight = tileSize * 1.2f;
    float spacing = tileSize * 0.5f;
    float margin = tileSize * 0.3f;
    float centerX = window.getSize().x / 2.f;

    // --- Title ---
    title.setFont(font);
    title.setString("MINESWEEPER");
    title.setCharacterSize(static_cast<unsigned int>(tileSize * 1.1f));
    title.setFillColor(sf::Color::Black);
    title.setOrigin(title.getLocalBounds().width / 2.f, title.getLocalBounds().height / 2.f);
    title.setPosition(centerX, tileSize * 1.5f);

    float modeGroupStartY = title.getPosition().y + tileSize * 2.f;

    // --- Mode Buttons ---
    std::string labels[3] = { "Normal", "RFR", "Hardcore" };
    for (int i = 0; i < 3; i++) {
        buttons[i].setSize(sf::Vector2f(buttonWidth, buttonHeight));
        buttons[i].setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));
        buttons[i].setOutlineColor(sf::Color::Black);
        buttons[i].setOutlineThickness(2.f);
        buttons[i].setOrigin(buttonWidth / 2.f, buttonHeight / 2.f);
        buttons[i].setPosition(centerX, modeGroupStartY + spacing + (buttonHeight + spacing) * i);

        buttonTexts[i].setFont(font);
        buttonTexts[i].setString(labels[i]);
        buttonTexts[i].setCharacterSize(static_cast<unsigned int>(tileSize * 0.8f));
        buttonTexts[i].setFillColor(sf::Color::Black);
        sf::FloatRect textBounds = buttonTexts[i].getLocalBounds();
        buttonTexts[i].setOrigin(textBounds.left + textBounds.width / 2.f, textBounds.top + textBounds.height / 2.f);
        buttonTexts[i].setPosition(buttons[i].getPosition());
    }

    // --- Question Mark Buttons ---
    for (int i = 0; i < 2; i++) {
        float radius = buttonHeight * 0.3f;
        questionMarks[i].setRadius(radius);
        questionMarks[i].setFillColor(getBrightnessAdjustedColor(180.f, 180.f, 250.f, currentSettings.brightness));
        questionMarks[i].setOrigin(radius, radius);
        questionMarks[i].setPosition(buttons[i + 1].getPosition().x + buttonWidth / 2.f + radius + 5.f, buttons[i + 1].getPosition().y);

        questionTexts[i].setFont(font);
        questionTexts[i].setString("?");
        questionTexts[i].setCharacterSize(static_cast<unsigned int>(buttonHeight * 0.8f));
        questionTexts[i].setFillColor(sf::Color::Black);
        sf::FloatRect qBounds = questionTexts[i].getLocalBounds();
        questionTexts[i].setOrigin(qBounds.left + qBounds.width / 2.f, qBounds.top + qBounds.height / 2.f);
        questionTexts[i].setPosition(questionMarks[i].getPosition());
    }

    // --- Settings Button ---
    settingsButton.setSize(sf::Vector2f(tileSize * 3.0f, tileSize * 1.1f));
    settingsButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));
    settingsButton.setOutlineColor(sf::Color::Black);
    settingsButton.setOutlineThickness(2.f);
    settingsButton.setPosition(window.getSize().x - settingsButton.getSize().x - margin, margin);

    // --- Settings Text ---
    settingsText.setFont(font);
    settingsText.setString("Settings");
    settingsText.setCharacterSize(static_cast<unsigned int>(characterSize));
    settingsText.setFillColor(sf::Color::Black);
    sf::FloatRect sBounds = settingsText.getLocalBounds();
    settingsText.setOrigin(sBounds.left + sBounds.width / 2.f, sBounds.top + sBounds.height / 2.f);
    settingsText.setPosition(
        settingsButton.getPosition().x + settingsButton.getSize().x / 2.f,
        settingsButton.getPosition().y + settingsButton.getSize().y / 2.f
    );
}

GameMode showFrontPage(sf::RenderWindow& window, sf::Font& font, MinesweeperGame& game, GameSettings& currentSettings) {

    // Declare UI elements
    std::vector<sf::RectangleShape> buttons(3);
    std::vector<sf::Text> buttonTexts(3);
    sf::Text title;
    sf::RectangleShape settingsButton;
    sf::Text settingsText;
    sf::CircleShape questionMarks[2];
    sf::Text questionTexts[2];

    // Call the setup function
    intialFrontPage(window, font, game, buttons, buttonTexts, title, settingsButton, settingsText, questionMarks, questionTexts, currentSettings);

    // === Event Loop ===
    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                return GameMode::NONE;
            }

            if (event.type == sf::Event::MouseButtonPressed) {
                sf::Vector2f mousePosF = window.mapPixelToCoords({ event.mouseButton.x, event.mouseButton.y });

                for (int i = 0; i < 3; i++) {
                    if (buttons[i].getGlobalBounds().contains(mousePosF)) {
                        return static_cast<GameMode>(i);
                    }
                }
            }
            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mousePos = window.mapPixelToCoords({ event.mouseButton.x, event.mouseButton.y });

                if (settingsButton.getGlobalBounds().contains(mousePos)) {
                    auto newSettings = runSettingsPage(window, font, currentSettings);
                    if (newSettings) {
                        currentSettings = *newSettings;
                        saveSettingsToFile(currentSettings, "settings.txt");
                        // Apply V-Sync
                        window.setVerticalSyncEnabled(currentSettings.vsyncEnabled);
                        game.setTileSize(currentSettings.tileSize);

                        intialFrontPage(window, font, game, buttons, buttonTexts, title, settingsButton, settingsText, questionMarks, questionTexts,currentSettings);
                        // (optional) Apply brightness or tile size if needed globally
                    }
                }
            }
        }

        // === Hover Tooltip ===
        bool showTooltip = false;
        sf::Vector2f tooltipPos;
        std::string tooltipText = "";

        // ==== Hover Effects ====
        sf::Vector2i mousePixel = sf::Mouse::getPosition(window);
        sf::Vector2f mouseWorld = window.mapPixelToCoords(mousePixel);

        for (int i = 0; i < 3; i++) {
            if (buttons[i].getGlobalBounds().contains(mouseWorld)) {
                buttons[i].setFillColor(getBrightnessAdjustedColor(220.f, 220.f, 220.f, currentSettings.brightness)); // Hover color
            }
            else {
                buttons[i].setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness)); // Normal
            }
        }

        for (int i = 0; i < 2; i++) {
            if (questionMarks[i].getGlobalBounds().contains(mouseWorld)) {
                questionMarks[i].setFillColor(getBrightnessAdjustedColor(200.f, 220.f, 255.f, currentSettings.brightness)); // Hover color
                showTooltip = true;

                tooltipPos = mouseWorld + sf::Vector2f(15, 15); // Right-down corner of mouse

                if (i == 0) {
                    tooltipText =
                        "Random Flag Removed Mode:\n"
                        "Easy: 2–5s remove flag\n"
                        "Medium: 5–10s\n"
                        "Hard: 4–8s\n"
                        "If no flag is placed, you LOSE";
                }
                else {
                    tooltipText =
                        "Hardcore Mode:\n"
                        "Start 2x2, 3 mines\n"
                        "Win: 3x3 → 4x4\n"
                        "Lose: size -1";
                }
            }
            else {
                questionMarks[i].setFillColor(getBrightnessAdjustedColor(180.f, 180.f, 250.f, currentSettings.brightness));
            }
        }

        if (settingsButton.getGlobalBounds().contains(mouseWorld)) {
            settingsButton.setFillColor(getBrightnessAdjustedColor(220.f, 220.f, 220.f, currentSettings.brightness));  // Hover gray
        }
        else {
            settingsButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));  // Normal gray
        }

        // Draw background
        window.clear(getBrightnessAdjustedColor(130.f, 200.f, 160.f, currentSettings.brightness));  // Same as top bar

        window.draw(title);
        for (int i = 0; i < 3; i++) {
            window.draw(buttons[i]);
            window.draw(buttonTexts[i]);
        }

        for (int i = 0; i < 2; i++) {
            window.draw(questionMarks[i]);
            window.draw(questionTexts[i]);
        }

        if (showTooltip) {
            sf::Text tip(sf::String::fromUtf8(tooltipText.begin(), tooltipText.end()), font, static_cast<unsigned int>(game.getTileSize() * 0.4f));
            tip.setFillColor(sf::Color::Black);

            sf::FloatRect tipBounds = tip.getLocalBounds();

            float paddingX = 8.f;
            float paddingY = 10.f;

            sf::Vector2f boxSize(tipBounds.width + paddingX * 2, tipBounds.height + paddingY * 2);

            sf::RectangleShape tipBg(boxSize);
            tipBg.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 220.f, currentSettings.brightness)); // Light yellow
            tipBg.setOutlineColor(sf::Color::Black);
            tipBg.setOutlineThickness(1.f);

            tipBg.setPosition(tooltipPos);

            // Fix the text position: remove SFML's weird top offset
            tip.setPosition(tooltipPos.x + paddingX, tooltipPos.y + paddingY - tipBounds.top);

            window.draw(tipBg);
            window.draw(tip);
        }
        window.draw(settingsButton);
        window.draw(settingsText);

        window.display();
    }



    return GameMode::NORMAL; // fallback
}

