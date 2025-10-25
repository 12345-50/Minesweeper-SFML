#ifndef GAMEMODE_H
#define GAMEMODE_H

#include <string>
#include <SFML/Graphics.hpp>
#include "minesweeper.h"
#include "settings.h"

enum class GameMode {
    NORMAL,
    RFR,
    HARDCORE,
    NONE
};

// Convert GameMode to string for UI display
std::string gameModeToString(GameMode mode);

// Get description for each GameMode
std::string gameModeDescription(GameMode mode);

// Show front page menu and return selected GameMode
GameMode showFrontPage(sf::RenderWindow& window, sf::Font& font, MinesweeperGame& game, GameSettings& currentSettings);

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
);

#endif // GAMEMODE_H