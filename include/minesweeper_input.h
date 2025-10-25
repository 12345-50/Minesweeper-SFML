#ifndef MINESWEEPER_INPUT_H
#define MINESWEEPER_INPUT_H

#include <SFML/Graphics.hpp>
#include "minesweeper.h"
#include <unordered_set>

// Handle mouse tile press and release
void handleMouseTileClick(const sf::Event& event, MinesweeperGame& game, const sf::RenderWindow& window, bool& isMouseHeld, int& pressedMouseIdx,
    sf::Mouse::Button& heldMouseButton, bool& skipNextMouseRelease, bool difficultyMenuOpen,
    std::unordered_set<int>& dropPressedTiles, bool& timerStarted, int offsetX, int offsetY);

// Handle spacebar hold and release
void handleSpacebarHoldRelease(const sf::Event& event, MinesweeperGame& game, bool& spacebarHeld, int& spacebarPressedIdx,
    std::unordered_set<int>& dropPressedTiles, const sf::RenderWindow& window, int offsetX, int offsetY);

// Handle mouse tile press and release
void handleMouseTileClick2(const sf::Event& event, MinesweeperGame& game, const sf::RenderWindow& window, bool& isMouseHeld,
    sf::Mouse::Button& heldMouseButton, bool& skipNextMouseRelease, bool difficultyMenuOpen,
    std::unordered_set<int>& dropPressedTiles, bool& timerStarted, int offsetX, int offsetY);

// Handle spacebar hold and release
void handleSpacebarHoldRelease2(const sf::Event& event, MinesweeperGame& game, bool& spacebarHeld,
    std::unordered_set<int>& dropPressedTiles, const sf::RenderWindow& window, int offsetX, int offsetY);

#endif
