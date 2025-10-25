#include "game_loop.h"
#include <windows.h>

void updateUI(
    MinesweeperGame& game,
    sf::RenderWindow& window,
    sf::Font& font,
    GameSettings& currentSettings,

    sf::RectangleShape& restartButton,
    sf::Text& restartText,
    sf::Text& minesLeftText,
    sf::Text& timerText,
    sf::RectangleShape& difficultyButton,
    sf::Text& difficultyText,
    sf::RectangleShape& exitButton,
    sf::Text& exitText,
    sf::RectangleShape& confirmButton,
    sf::Text& confirmText,
    sf::RectangleShape& closeButton,
    sf::Text& closeText,
    sf::RectangleShape& customWidthBox,
    sf::RectangleShape& customHeightBox,
    sf::RectangleShape& customMinesBox,
    sf::RectangleShape& customLowTimeBox,
    sf::RectangleShape& customHighTimeBox,
    sf::Text& inputWidthText,
    sf::Text& inputHeightText,
    sf::Text& inputMinesText,
    sf::Text& inputLowTimeText,
    sf::Text& inputHighTimeText,
    sf::Text& endText,
    sf::RectangleShape& popupBg
);

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
  
    GameSettings currentSettings = loadSettingsFromFile("settings.txt");
    // ==== GAME STATE ====
    MinesweeperGame game;
    game.initialize(9, 9, 10, currentSettings.tileSize, 2.75f);
    sf::Font font;
    if (!font.loadFromFile("assets/DejaVuSans.ttf")) {
        return 1;
    }
    
    sf::RenderWindow window(sf::VideoMode(
        game.getWidth() * game.getTileSize(),
        game.getHeight() * game.getTileSize() + game.getTileSize() * game.getTopBarRatio()
   ), "Minesweeper");


    float character_size = game.getTileSize() * 0.6f;

    // ==== INITIALIZE RESTART BUTTON ====
    sf::RectangleShape restartButton(sf::Vector2f(game.getTileSize() * 3, game.getTileSize()));
    restartButton.setPosition((game.getWidth() * game.getTileSize() - restartButton.getSize().x) / 2.0f, game.getTileSize() * 1.5f);
    restartButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));
    restartButton.setOutlineColor(sf::Color::Black);
    restartButton.setOutlineThickness(2);

    sf::Text restartText("Restart", font, static_cast<unsigned int>(character_size));
    restartText.setFillColor(sf::Color::Black);
    sf::FloatRect restartBounds = restartText.getLocalBounds();
    restartText.setOrigin(restartBounds.left + restartBounds.width / 2.0f, restartBounds.top + restartBounds.height / 2.0f);
    restartText.setPosition(restartButton.getPosition().x + restartButton.getSize().x / 2.0f, restartButton.getPosition().y + restartButton.getSize().y / 2.0f);


    // ==== INITIALIZE MINESLEFT TEXT ====
    sf::Text minesLeftText;
    minesLeftText.setFont(font);
    minesLeftText.setCharacterSize(static_cast<unsigned int>(character_size));
    minesLeftText.setFillColor(getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness));
    minesLeftText.setPosition(window.getSize().x - game.getTileSize() * 0.1f, game.getTileSize() * 2.f);

    // ==== INITIALIZE TIMER TEXT ====
    sf::Text timerText;
    timerText.setFont(font);
    timerText.setCharacterSize(static_cast<unsigned int>(character_size));
    timerText.setFillColor(getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness));
    {
        timerText.setString("000");
    sf::FloatRect timerBounds = timerText.getLocalBounds();
    timerText.setOrigin(0.f, timerBounds.top + timerBounds.height / 2.0f);
    }
    timerText.setPosition(10, minesLeftText.getPosition().y);
    

    // ==== INITIALIZE DIFFICULTY BUTTON ====
    sf::RectangleShape difficultyButton(sf::Vector2f(game.getTileSize() * 3, game.getTileSize()));
    difficultyButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));
    difficultyButton.setOutlineColor(sf::Color::Black);
    difficultyButton.setOutlineThickness(2);
    difficultyButton.setPosition(0, game.getTileSize() * 0.25f);

    sf::Text difficultyText;
    difficultyText.setFont(font); 
    difficultyText.setString("Difficulty");
    difficultyText.setCharacterSize(static_cast<unsigned int> (character_size));
    difficultyText.setFillColor(sf::Color::Black);
    sf::FloatRect diffTextBounds = difficultyText.getLocalBounds();
    difficultyText.setOrigin(diffTextBounds.left + diffTextBounds.width / 2.0f, diffTextBounds.top + diffTextBounds.height / 2.0f);
    difficultyText.setPosition(
        difficultyButton.getPosition().x + difficultyButton.getSize().x / 2.0f,
        difficultyButton.getPosition().y + difficultyButton.getSize().y / 2.0f);


    // ==== WIN\LOSE TEXT ====
    sf::Text endText;
    endText.setFont(font);
    endText.setCharacterSize(static_cast<unsigned int>(character_size));

    // Difficulty popup size and position
    sf::Vector2f popupSize(game.getTileSize() * 9, game.getTileSize() * 5.6f);
    sf::Vector2f popupPos(0.f, difficultyButton.getPosition().y + difficultyButton.getSize().y);

    // Popup background
    sf::RectangleShape popupBg(popupSize);
    popupBg.setPosition(popupPos);
    popupBg.setFillColor(getBrightnessAdjustedColor(220.f, 220.f, 220.f, currentSettings.brightness));
    popupBg.setOutlineColor(sf::Color::Black);
    popupBg.setOutlineThickness(2);

    // Position constants for columns inside popup
    float padding = game.getTileSize() * 0.3f;
    float startX = popupPos.x + padding;
    float colWidthX = startX + game.getTileSize() * 3.0f;
    float colHeightX = startX + game.getTileSize() * 4.5f;
    float colMinesX = startX + game.getTileSize() * 6.0f;
    float headerY = popupPos.y + game.getTileSize() * 0.1f;

    // Close button "X"
    float margin = game.getTileSize() * 0.125f;
    sf::RectangleShape closeButton(sf::Vector2f(game.getTileSize() * 0.8f, game.getTileSize() * 0.8f));
    closeButton.setPosition(
        popupPos.x + popupSize.x - closeButton.getSize().x - margin,
        popupPos.y + margin
    );
    closeButton.setFillColor(getBrightnessAdjustedColor(180.f, 50.f, 50.f, currentSettings.brightness));
    closeButton.setOutlineColor(sf::Color::Black);
    closeButton.setOutlineThickness(2);

    sf::Text closeText;
    closeText.setFont(font);
    closeText.setString("X");
    closeText.setCharacterSize(static_cast<unsigned int>(character_size * 1.0f));
    closeText.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));
    sf::FloatRect closeTextBounds = closeText.getLocalBounds();
    closeText.setOrigin(closeTextBounds.left + closeTextBounds.width / 2.f, closeTextBounds.top + closeTextBounds.height / 2.f);
    closeText.setPosition(
        closeButton.getPosition().x + closeButton.getSize().x / 2.f,
        closeButton.getPosition().y + closeButton.getSize().y / 2.f);


    // --- Custom input boxes for width, height, mines ---
    sf::RectangleShape customWidthBox(sf::Vector2f(game.getTileSize() * 1.4f, game.getTileSize() * 0.7f));
    sf::RectangleShape customHeightBox(sf::Vector2f(game.getTileSize() * 1.4f, game.getTileSize() * 0.7f));
    sf::RectangleShape customMinesBox(sf::Vector2f(game.getTileSize() * 1.4f, game.getTileSize() * 0.7f));
    sf::RectangleShape customLowTimeBox(sf::Vector2f(game.getTileSize() * 1.4f, game.getTileSize() * 0.7f));
    sf::RectangleShape customHighTimeBox(sf::Vector2f(game.getTileSize() * 1.4f, game.getTileSize() * 0.7f));

    float startY = popupPos.y + game.getTileSize() * 0.1f;
    float rowHeight = game.getTileSize() * 0.9f;
    float customRowY = startY + rowHeight * 4;
    float inputBoxY = customRowY + game.getTileSize() * 0.1f;
    float inputBoxY2 = inputBoxY + rowHeight;


    customWidthBox.setPosition(colWidthX, inputBoxY);
    customHeightBox.setPosition(colHeightX, inputBoxY);
    customMinesBox.setPosition(colMinesX, inputBoxY);
    customLowTimeBox.setPosition(colWidthX, inputBoxY2);
    customHighTimeBox.setPosition(colHeightX, inputBoxY2);

    customWidthBox.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));
    customHeightBox.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));
    customMinesBox.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));
    customLowTimeBox.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));
    customHighTimeBox.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));

    customWidthBox.setOutlineColor(sf::Color::Black);
    customHeightBox.setOutlineColor(sf::Color::Black);
    customMinesBox.setOutlineColor(sf::Color::Black);
    customLowTimeBox.setOutlineColor(sf::Color::Black);
    customHighTimeBox.setOutlineColor(sf::Color::Black);

    customWidthBox.setOutlineThickness(2);
    customHeightBox.setOutlineThickness(2);
    customMinesBox.setOutlineThickness(2);
    customLowTimeBox.setOutlineThickness(2);
    customHighTimeBox.setOutlineThickness(2);

    // Text for inside the input boxes (editable)
    sf::Text inputWidthText("", font, static_cast<unsigned int>(character_size * 0.6f));
    inputWidthText.setFillColor(sf::Color::Black);
    inputWidthText.setPosition(customWidthBox.getPosition().x + 5, customWidthBox.getPosition().y + 5);

    sf::Text inputHeightText("", font, static_cast<unsigned int>(character_size * 0.6f));
    inputHeightText.setFillColor(sf::Color::Black);
    inputHeightText.setPosition(customHeightBox.getPosition().x + 5, customHeightBox.getPosition().y + 5);

    sf::Text inputMinesText("", font, static_cast<unsigned int>(character_size * 0.6f));
    inputMinesText.setFillColor(sf::Color::Black);
    inputMinesText.setPosition(customMinesBox.getPosition().x + 5, customMinesBox.getPosition().y + 5);

    sf::Text inputLowTimeText("", font, static_cast<unsigned int>(character_size * 0.6f));
    inputLowTimeText.setFillColor(sf::Color::Black);
    inputLowTimeText.setPosition(customLowTimeBox.getPosition().x + 5, customLowTimeBox.getPosition().y + 5);

    sf::Text inputHighTimeText("", font, static_cast<unsigned int>(character_size * 0.6f));
    inputHighTimeText.setFillColor(sf::Color::Black);
    inputHighTimeText.setPosition(customHighTimeBox.getPosition().x + 5, customHighTimeBox.getPosition().y + 5);

    // --- Input control ---
    std::string inputWidthStr = "9", inputHeightStr = "9", inputMinesStr = "10", inputHighTimeStr = "10", inputLowTimeStr = "5";

    // --- Confirm custom button ---
    sf::RectangleShape confirmButton(sf::Vector2f(game.getTileSize() * 3, game.getTileSize() * 0.7f));
    confirmButton.setPosition(startX, customMinesBox.getPosition().y + customMinesBox.getSize().y + game.getTileSize() * 0.2f);
    confirmButton.setFillColor(getBrightnessAdjustedColor(100.f, 200.f, 100.f, currentSettings.brightness));
    confirmButton.setOutlineColor(sf::Color::Black);
    confirmButton.setOutlineThickness(2);

    sf::Text confirmText("Confirm", font, static_cast<unsigned int>(character_size * 0.6f));
    confirmText.setFillColor(sf::Color::Black);
    sf::FloatRect confirmTB = confirmText.getLocalBounds();
    confirmText.setOrigin(confirmTB.left + confirmTB.width / 2.f, confirmTB.top + confirmTB.height / 2.f);
    confirmText.setPosition(
        confirmButton.getPosition().x + confirmButton.getSize().x / 2.f,
        confirmButton.getPosition().y + confirmButton.getSize().y / 2.f
    );

    // ==== INITIALIZE EXIT BUTTON ====
    sf::RectangleShape exitButton(sf::Vector2f(game.getTileSize() * 2.2f, game.getTileSize()));
    exitButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));
    exitButton.setOutlineColor(sf::Color::Black);
    exitButton.setOutlineThickness(2);
    exitButton.setPosition(
        window.getSize().x - exitButton.getSize().x ,
        difficultyButton.getPosition().y
    );

    sf::Text exitText("EXIT", font, static_cast<unsigned int>(character_size * 0.8f));
    exitText.setFillColor(sf::Color::Black);
    sf::FloatRect exitTextBounds = exitText.getLocalBounds();
    exitText.setOrigin(exitTextBounds.left + exitTextBounds.width / 2.f, exitTextBounds.top + exitTextBounds.height / 2.f);
    exitText.setPosition(
        exitButton.getPosition().x + exitButton.getSize().x / 2.f,
        exitButton.getPosition().y + exitButton.getSize().y / 2.f
    );

    std::vector<DifficultyOption> options;

    while (true) {
        GameMode mode = showFrontPage(window, font, game, currentSettings);
        updateUI(
            game,
            window,
            font,
            currentSettings,

            restartButton,
            restartText,
            minesLeftText,
            timerText,
            difficultyButton,
            difficultyText,
            exitButton,
            exitText,
            confirmButton,
            confirmText,
            closeButton,
            closeText,
            customWidthBox,
            customHeightBox,
            customMinesBox,
            customLowTimeBox,
            customHighTimeBox,
            inputWidthText,
            inputHeightText,
            inputMinesText,
            inputLowTimeText,
            inputHighTimeText,
            endText,
            popupBg
        );
        popupSize = sf::Vector2f(game.getTileSize() * 9, game.getTileSize() * 5.6f);
        popupPos = sf::Vector2f(0.f, difficultyButton.getPosition().y + difficultyButton.getSize().y);
        if (mode == GameMode::NONE) {
            break;
        }
        else if (mode == GameMode::NORMAL) {
            padding = game.getTileSize() * 0.3f;
            startX = popupPos.x + padding;
            confirmButton.setPosition(startX, customMinesBox.getPosition().y + customMinesBox.getSize().y + game.getTileSize() * 0.2f);
            sf::FloatRect confirmTB = confirmText.getLocalBounds();
            confirmText.setOrigin(confirmTB.left + confirmTB.width / 2.f, confirmTB.top + confirmTB.height / 2.f);
            confirmText.setPosition(
                confirmButton.getPosition().x + confirmButton.getSize().x / 2.f,
                confirmButton.getPosition().y + confirmButton.getSize().y / 2.f
            );

            popupBg.setSize(sf::Vector2f(game.getTileSize() * 9.f, game.getTileSize() * 5.5f));
            initializeDifficultyOptions(options, font, popupPos, popupSize, game.getTileSize());

            std::optional<bool> result;
            if (currentSettings.strictConfirm)
                result = runNormalMode2(window, game, currentSettings, options, font, restartButton, restartText, difficultyButton, difficultyText, minesLeftText, timerText, popupBg, closeButton, closeText, customWidthBox, customHeightBox, customMinesBox, confirmButton, inputWidthStr, inputHeightStr, inputMinesStr, confirmText, endText, inputWidthText, inputHeightText, inputMinesText, exitButton, exitText);
            else
                result = runNormalMode(window, game, currentSettings, options, font, restartButton, restartText, difficultyButton, difficultyText, minesLeftText, timerText, popupBg, closeButton, closeText, customWidthBox, customHeightBox, customMinesBox, confirmButton, inputWidthStr, inputHeightStr, inputMinesStr, confirmText, endText, inputWidthText, inputHeightText, inputMinesText, exitButton, exitText);
            if (!result.has_value() || !result.value()) break;
        }
        else if (mode == GameMode::RFR) {
            padding = game.getTileSize() * 0.3f;
            startX = popupPos.x + padding;
            confirmButton.setPosition(startX, customLowTimeBox.getPosition().y + customLowTimeBox.getSize().y + game.getTileSize() * 0.2f);
            sf::FloatRect confirmTB = confirmText.getLocalBounds();
            confirmText.setOrigin(confirmTB.left + confirmTB.width / 2.f, confirmTB.top + confirmTB.height / 2.f);
            confirmText.setPosition(
                confirmButton.getPosition().x + confirmButton.getSize().x / 2.f,
                confirmButton.getPosition().y + confirmButton.getSize().y / 2.f
            );
            popupBg.setSize(sf::Vector2f(game.getTileSize() * 9.f, game.getTileSize() * 6.5f));
            initializeDifficultyOptionsForRFR(options, font, popupPos, popupSize, game.getTileSize());

            std::optional<bool> result;
            if (currentSettings.strictConfirm)
                result = runRFRMode2(window, game, currentSettings, options, font, restartButton, restartText, difficultyButton, difficultyText, minesLeftText, timerText, popupBg, closeButton, closeText, customWidthBox, customHeightBox, customMinesBox, customLowTimeBox, customHighTimeBox, confirmButton, inputWidthStr, inputHeightStr, inputMinesStr, inputLowTimeStr, inputHighTimeStr, confirmText, endText, inputWidthText, inputHeightText, inputMinesText, inputLowTimeText, inputHighTimeText, exitButton, exitText);
            else
                result = runRFRMode(window, game, currentSettings, options, font, restartButton, restartText, difficultyButton, difficultyText, minesLeftText, timerText, popupBg, closeButton, closeText, customWidthBox, customHeightBox, customMinesBox, customLowTimeBox, customHighTimeBox, confirmButton, inputWidthStr, inputHeightStr, inputMinesStr, inputLowTimeStr, inputHighTimeStr, confirmText, endText, inputWidthText, inputHeightText, inputMinesText, inputLowTimeText, inputHighTimeText, exitButton, exitText);
            if (!result.has_value() || !result.value()) break;
        }
        else if (mode == GameMode::HARDCORE) {
            std::optional<bool> result;
            if (currentSettings.strictConfirm)
                result = runHardcoreMode2(window, game, currentSettings, font, minesLeftText, endText, exitButton, exitText);
            else 
                result = runHardcoreMode(window, game, currentSettings, font, minesLeftText, endText, exitButton, exitText);
            if (!result.has_value() || !result.value()) break;
        }
        else {
            break;
        }
    }

    return 0;
}

void updateUI(
    MinesweeperGame& game,
    sf::RenderWindow& window,
    sf::Font& font,
    GameSettings& currentSettings,

    sf::RectangleShape& restartButton,
    sf::Text& restartText,
    sf::Text& minesLeftText,
    sf::Text& timerText,
    sf::RectangleShape& difficultyButton,
    sf::Text& difficultyText,
    sf::RectangleShape& exitButton,
    sf::Text& exitText,
    sf::RectangleShape& confirmButton,
    sf::Text& confirmText,
    sf::RectangleShape& closeButton,
    sf::Text& closeText,
    sf::RectangleShape& customWidthBox,
    sf::RectangleShape& customHeightBox,
    sf::RectangleShape& customMinesBox,
    sf::RectangleShape& customLowTimeBox,
    sf::RectangleShape& customHighTimeBox,
    sf::Text& inputWidthText,
    sf::Text& inputHeightText,
    sf::Text& inputMinesText,
    sf::Text& inputLowTimeText,
    sf::Text& inputHighTimeText,
    sf::Text& endText,
    sf::RectangleShape& popupBg
) {
    float tileSize = static_cast<float>(game.getTileSize());
    float character_size = tileSize * 0.6f;

    // Update Restart button
    restartButton.setSize(sf::Vector2f(tileSize * 3, tileSize));
    restartButton.setPosition((game.getWidth() * tileSize - restartButton.getSize().x) / 2.0f, tileSize * 1.5f);
    restartButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));

    restartText.setCharacterSize(static_cast<unsigned int>(character_size));
    sf::FloatRect restartBounds = restartText.getLocalBounds();
    restartText.setOrigin(restartBounds.left + restartBounds.width / 2.f, restartBounds.top + restartBounds.height / 2.f);
    restartText.setPosition(
        restartButton.getPosition().x + restartButton.getSize().x / 2.f,
        restartButton.getPosition().y + restartButton.getSize().y / 2.f
    );

    // Mines left text
    minesLeftText.setCharacterSize(static_cast<unsigned int>(character_size));
    minesLeftText.setPosition(window.getSize().x - tileSize * 0.1f, tileSize * 2.f);
    minesLeftText.setFillColor(getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness));

    // Timer
    timerText.setCharacterSize(static_cast<unsigned int>(character_size));
    timerText.setFillColor(getBrightnessAdjustedColor(255.f, 0.f, 0.f, currentSettings.brightness));
    {
        timerText.setString("000");
        sf::FloatRect timerBounds = timerText.getLocalBounds();
        timerText.setOrigin(0.f, timerBounds.top + timerBounds.height / 2.f);
    }
    timerText.setPosition(10, minesLeftText.getPosition().y);

    // Difficulty Button
    difficultyButton.setSize(sf::Vector2f(tileSize * 3, tileSize));
    difficultyButton.setPosition(0, tileSize * 0.25f);
    difficultyButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));

    difficultyText.setCharacterSize(static_cast<unsigned int>(character_size));
    sf::FloatRect diffBounds = difficultyText.getLocalBounds();
    difficultyText.setOrigin(diffBounds.left + diffBounds.width / 2.f, diffBounds.top + diffBounds.height / 2.f);
    difficultyText.setPosition(
        difficultyButton.getPosition().x + difficultyButton.getSize().x / 2.f,
        difficultyButton.getPosition().y + difficultyButton.getSize().y / 2.f
    );

    // Exit button
    exitButton.setSize(sf::Vector2f(tileSize * 2.2f, tileSize));
    exitButton.setPosition(window.getSize().x - exitButton.getSize().x, difficultyButton.getPosition().y);
    exitButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));

    exitText.setCharacterSize(static_cast<unsigned int>(character_size * 0.8f));
    sf::FloatRect exitTextBounds = exitText.getLocalBounds();
    exitText.setOrigin(exitTextBounds.left + exitTextBounds.width / 2.f, exitTextBounds.top + exitTextBounds.height / 2.f);
    exitText.setPosition(
        exitButton.getPosition().x + exitButton.getSize().x / 2.f,
        exitButton.getPosition().y + exitButton.getSize().y / 2.f
    );

    // Popup size and position
    sf::Vector2f popupSize(tileSize * 9, tileSize * 5.6f);
    sf::Vector2f popupPos(0.f, difficultyButton.getPosition().y + difficultyButton.getSize().y);
    popupBg.setSize(popupSize);
    popupBg.setPosition(popupPos);
    popupBg.setFillColor(getBrightnessAdjustedColor(220.f, 220.f, 220.f, currentSettings.brightness));

    // Column X
    float padding = tileSize * 0.3f;
    float startX = popupPos.x + padding;
    float colWidthX = startX + tileSize * 3.0f;
    float colHeightX = startX + tileSize * 4.5f;
    float colMinesX = startX + tileSize * 6.0f;
    float headerY = popupPos.y + tileSize * 0.1f;

    float rowHeight = tileSize * 0.9f;
    float customRowY = headerY + rowHeight * 4;
    float inputBoxY = customRowY + tileSize * 0.1f;
    float inputBoxY2 = inputBoxY + rowHeight;

    // Input box sizes and positions
    sf::Vector2f boxSize(tileSize * 1.4f, tileSize * 0.7f);

    customWidthBox.setSize(boxSize);
    customHeightBox.setSize(boxSize);
    customMinesBox.setSize(boxSize);
    customLowTimeBox.setSize(boxSize);
    customHighTimeBox.setSize(boxSize);

    customWidthBox.setPosition(colWidthX, inputBoxY);
    customHeightBox.setPosition(colHeightX, inputBoxY);
    customMinesBox.setPosition(colMinesX, inputBoxY);
    customLowTimeBox.setPosition(colWidthX, inputBoxY2);
    customHighTimeBox.setPosition(colHeightX, inputBoxY2);

    customWidthBox.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));
    customHeightBox.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));
    customMinesBox.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));
    customLowTimeBox.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));
    customHighTimeBox.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));

    // Texts inside input boxes
    inputWidthText.setCharacterSize(static_cast<unsigned int>(character_size * 0.6f));
    inputWidthText.setPosition(customWidthBox.getPosition().x + 5, customWidthBox.getPosition().y + 5);

    inputHeightText.setCharacterSize(static_cast<unsigned int>(character_size * 0.6f));
    inputHeightText.setPosition(customHeightBox.getPosition().x + 5, customHeightBox.getPosition().y + 5);

    inputMinesText.setCharacterSize(static_cast<unsigned int>(character_size * 0.6f));
    inputMinesText.setPosition(customMinesBox.getPosition().x + 5, customMinesBox.getPosition().y + 5);

    inputLowTimeText.setCharacterSize(static_cast<unsigned int>(character_size * 0.6f));
    inputLowTimeText.setPosition(customLowTimeBox.getPosition().x + 5, customLowTimeBox.getPosition().y + 5);

    inputHighTimeText.setCharacterSize(static_cast<unsigned int>(character_size * 0.6f));
    inputHighTimeText.setPosition(customHighTimeBox.getPosition().x + 5, customHighTimeBox.getPosition().y + 5);

    // Confirm button inside popup
    confirmButton.setSize(sf::Vector2f(tileSize * 3, tileSize * 0.7f));
    confirmButton.setPosition(startX, customMinesBox.getPosition().y + customMinesBox.getSize().y + tileSize * 0.2f);
    confirmButton.setFillColor(getBrightnessAdjustedColor(100.f, 200.f, 100.f, currentSettings.brightness));

    confirmText.setCharacterSize(static_cast<unsigned int>(character_size * 0.6f));
    sf::FloatRect confirmTB = confirmText.getLocalBounds();
    confirmText.setOrigin(confirmTB.left + confirmTB.width / 2.f, confirmTB.top + confirmTB.height / 2.f);
    confirmText.setPosition(
        confirmButton.getPosition().x + confirmButton.getSize().x / 2.f,
        confirmButton.getPosition().y + confirmButton.getSize().y / 2.f
    );

    // Close button "X"
    float margin = tileSize * 0.125f;
    sf::Vector2f closeSize(tileSize * 0.8f, tileSize * 0.8f);
    closeButton.setSize(closeSize);
    closeButton.setPosition(
        popupPos.x + popupSize.x - closeButton.getSize().x - margin,
        popupPos.y + margin
    );
    closeButton.setFillColor(getBrightnessAdjustedColor(180.f, 50.f, 50.f, currentSettings.brightness));

    closeText.setCharacterSize(static_cast<unsigned int>(character_size * 1.0f));
    closeText.setString("X");
    sf::FloatRect closeTextBounds = closeText.getLocalBounds();
    closeText.setOrigin(closeTextBounds.left + closeTextBounds.width / 2.f, closeTextBounds.top + closeTextBounds.height / 2.f);
    closeText.setPosition(
        closeButton.getPosition().x + closeButton.getSize().x / 2.f,
        closeButton.getPosition().y + closeButton.getSize().y / 2.f
    );
    closeText.setFillColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));

    endText.setCharacterSize(static_cast<unsigned int>(character_size));
}
