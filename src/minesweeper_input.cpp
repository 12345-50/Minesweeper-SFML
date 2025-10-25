#include "minesweeper_input.h"

void handleMouseTileClick(const sf::Event& event, MinesweeperGame& game, const sf::RenderWindow& window, bool& isMouseHeld, int& pressedMouseIdx,
    sf::Mouse::Button& heldMouseButton, bool& skipNextMouseRelease, bool difficultyMenuOpen,
    std::unordered_set<int>& dropPressedTiles, bool& timerStarted, int offsetX, int offsetY) {
    if (game.isGameOver() || difficultyMenuOpen) return;

    if (skipNextMouseRelease) {
        skipNextMouseRelease = false;
        return;
    }

    int tileOffsetY = static_cast<int>(game.getTileSize() * 2.75f);

    sf::Vector2i mousePos = sf::Mouse::getPosition(window);
    int boardLeft = offsetX;
    int boardTop = (offsetY == 0)
        ? static_cast<int>(game.getTileSize() * 2.75f)
        : offsetY;
    int boardRight = boardLeft + game.getWidth() * game.getTileSize();
    int boardBottom = boardTop + game.getHeight() * game.getTileSize();

    // Block anything outside the board bounds
    if (mousePos.x < boardLeft || mousePos.x >= boardRight ||
        mousePos.y < boardTop || mousePos.y >= boardBottom) {
        return;  // or dropPressedTiles.clear(); etc
    }

    if (event.type == sf::Event::MouseButtonPressed) {
        if (event.mouseButton.y >= tileOffsetY) {
            int x = (event.mouseButton.x - offsetX) / game.getTileSize();
            int y;
            if (offsetY == 0)  y = (event.mouseButton.y - tileOffsetY) / game.getTileSize();
            else y = (event.mouseButton.y - offsetY) / game.getTileSize();
            int idx = y * game.getWidth() + x;

            if (idx >= 0 && idx < game.getWidth() * game.getHeight()) {
                isMouseHeld = true;
                pressedMouseIdx = idx;
                heldMouseButton = event.mouseButton.button;

                dropPressedTiles.clear();  // Reset first

                if (heldMouseButton == sf::Mouse::Left) {
                    if (game.isRevealed(idx) && game.getCellValue(idx) > 0) {
                        int row = idx / game.getWidth();
                        int col = idx % game.getWidth();

                        for (int dr = -1; dr <= 1; ++dr) {
                            for (int dc = -1; dc <= 1; ++dc) {
                                if (dr == 0 && dc == 0) continue;

                                int nr = row + dr;
                                int nc = col + dc;
                                if (nr >= 0 && nr < game.getHeight() && nc >= 0 && nc < game.getWidth()) {
                                    int nidx = nr * game.getWidth() + nc;
                                    if (!game.isRevealed(nidx) && !game.isFlagged(nidx)) {
                                        dropPressedTiles.insert(nidx);
                                    }
                                }
                            }
                        }
                    }
                    else if (!game.isRevealed(idx)) {
                        dropPressedTiles.insert(idx);
                    }
                }
                else if (heldMouseButton == sf::Mouse::Right) {
                    if (!game.isRevealed(idx)) {
                        dropPressedTiles.insert(idx);
                    }
                }
            }
        }
    }
    else if (event.type == sf::Event::MouseButtonReleased && isMouseHeld) {
        if (event.mouseButton.y >= tileOffsetY) {
            int x = (event.mouseButton.x - offsetX) / game.getTileSize();
            int y;
            if (offsetY == 0)  y = (event.mouseButton.y - tileOffsetY) / game.getTileSize();
            else y = (event.mouseButton.y - offsetY) / game.getTileSize();
            int idx = y * game.getWidth() + x;

            if (idx == pressedMouseIdx) {
                bool rightClick = (heldMouseButton == sf::Mouse::Right);

                // Only start timer on first left-click reveal
                if (!timerStarted && !rightClick && !game.isRevealed(idx)) {
                    timerStarted = true;
                }

                bool gameEnded = game.clickTile(idx, rightClick);
                if (gameEnded) {
                    dropPressedTiles.clear();
                }
            }
        }
        isMouseHeld = false;
        pressedMouseIdx = -1;
        dropPressedTiles.clear();
    }
}

void handleSpacebarHoldRelease(const sf::Event& event, MinesweeperGame& game, bool& spacebarHeld, int& spacebarPressedIdx,
    std::unordered_set<int>& dropPressedTiles, const sf::RenderWindow& window, int offsetX, int offsetY) {

    if (game.isGameOver()) return;

    int tileOffsetY = static_cast<int>(game.getTileSize() * 2.75f);

    sf::Vector2i mousePos = sf::Mouse::getPosition(window);
    int boardLeft = offsetX;
    int boardTop = (offsetY == 0)
        ? static_cast<int>(game.getTileSize() * 2.75f)
        : offsetY;
    int boardRight = boardLeft + game.getWidth() * game.getTileSize();
    int boardBottom = boardTop + game.getHeight() * game.getTileSize();

    if (mousePos.x < boardLeft || mousePos.x >= boardRight ||
        mousePos.y < boardTop || mousePos.y >= boardBottom) {
        spacebarPressedIdx = -1;
        dropPressedTiles.clear();
        return;
    }

    if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Space) {
        if (!spacebarHeld) {
            spacebarHeld = true;
            dropPressedTiles.clear();

            if (mousePos.y < tileOffsetY) {
                spacebarPressedIdx = -1;
                return;
            }

            int x = (mousePos.x - offsetX) / game.getTileSize();
            int y = (offsetY == 0)
                ? (mousePos.y - tileOffsetY) / game.getTileSize()
                : (mousePos.y - offsetY) / game.getTileSize();
            int idx = y * game.getWidth() + x;

            if (idx < 0 || idx >= game.getBoardSize()) {
                spacebarPressedIdx = -1;
                return;
            }

            spacebarPressedIdx = idx;

            if (game.isRevealed(idx) && game.getCellValue(idx) > 0) {
                int row = idx / game.getWidth();
                int col = idx % game.getWidth();

                for (int dr = -1; dr <= 1; ++dr) {
                    for (int dc = -1; dc <= 1; ++dc) {
                        if (dr == 0 && dc == 0) continue;

                        int nr = row + dr;
                        int nc = col + dc;
                        if (nr >= 0 && nr < game.getHeight() && nc >= 0 && nc < game.getWidth()) {
                            int nidx = nr * game.getWidth() + nc;
                            if (!game.isRevealed(nidx) && !game.isFlagged(nidx)) {
                                dropPressedTiles.insert(nidx);
                            }
                        }
                    }
                }
            }
            else if (!game.isRevealed(idx)) {
                dropPressedTiles.insert(idx);
            }
        }
    }
    else if (event.type == sf::Event::KeyReleased && event.key.code == sf::Keyboard::Space) {
        spacebarHeld = false;

        if (mousePos.y < tileOffsetY) {
            spacebarPressedIdx = -1;
            dropPressedTiles.clear();
            return;
        }

        int x = (mousePos.x - offsetX) / game.getTileSize();
        int y = (offsetY == 0)
            ? (mousePos.y - tileOffsetY) / game.getTileSize()
            : (mousePos.y - offsetY) / game.getTileSize();
        int idx = y * game.getWidth() + x;

        if (idx < 0 || idx >= game.getBoardSize()) {
            spacebarPressedIdx = -1;
            dropPressedTiles.clear();
            return;
        }

        if (idx == spacebarPressedIdx) {
            if (!game.isRevealed(idx)) {
                game.toggleFlag(idx);
            }
            else if (game.getCellValue(idx) > 0) {
                game.quickReveal(idx);
            }
        }

        dropPressedTiles.clear();
        spacebarPressedIdx = -1;
    }
}

void handleMouseTileClick2(const sf::Event& event, MinesweeperGame& game, const sf::RenderWindow& window, bool& isMouseHeld,
    sf::Mouse::Button& heldMouseButton, bool& skipNextMouseRelease, bool difficultyMenuOpen,
    std::unordered_set<int>& dropPressedTiles, bool& timerStarted, int offsetX, int offsetY) {

    if (game.isGameOver() || difficultyMenuOpen) return;

    if (skipNextMouseRelease) {
        skipNextMouseRelease = false;
        return;
    }

    int tileOffsetY = static_cast<int>(game.getTileSize() * 2.75f);

    sf::Vector2i mousePos = sf::Mouse::getPosition(window);
    int boardLeft = offsetX;
    int boardTop = (offsetY == 0) ? tileOffsetY : offsetY;
    int boardRight = boardLeft + game.getWidth() * game.getTileSize();
    int boardBottom = boardTop + game.getHeight() * game.getTileSize();

    // Block clicks outside the board bounds
    if (mousePos.x < boardLeft || mousePos.x >= boardRight ||
        mousePos.y < boardTop || mousePos.y >= boardBottom) {
        return;
    }

    if (event.type == sf::Event::MouseButtonPressed) {
        if (event.mouseButton.y >= tileOffsetY) {
            int x = (event.mouseButton.x - offsetX) / game.getTileSize();
            int y = (offsetY == 0)
                ? (event.mouseButton.y - tileOffsetY) / game.getTileSize()
                : (event.mouseButton.y - offsetY) / game.getTileSize();
            int idx = y * game.getWidth() + x;

            if (idx >= 0 && idx < game.getWidth() * game.getHeight()) {
                isMouseHeld = true;
                heldMouseButton = event.mouseButton.button;
                dropPressedTiles.clear();

                bool rightClick = (heldMouseButton == sf::Mouse::Right);

                // Hover effect logic
                if (!game.isRevealed(idx)) {
                    dropPressedTiles.insert(idx);
                }
                else if (!rightClick && game.getCellValue(idx) > 0) {
                    int row = idx / game.getWidth();
                    int col = idx % game.getWidth();
                    for (int dr = -1; dr <= 1; ++dr) {
                        for (int dc = -1; dc <= 1; ++dc) {
                            if (dr == 0 && dc == 0) continue;
                            int nr = row + dr;
                            int nc = col + dc;
                            if (nr >= 0 && nr < game.getHeight() && nc >= 0 && nc < game.getWidth()) {
                                int nidx = nr * game.getWidth() + nc;
                                if (!game.isRevealed(nidx) && !game.isFlagged(nidx)) {
                                    dropPressedTiles.insert(nidx);
                                }
                            }
                        }
                    }
                }

                // Start timer only on first left-click reveal
                if (!timerStarted && !rightClick && !game.isRevealed(idx)) {
                    timerStarted = true;
                }

                // Trigger action immediately on press
                bool gameEnded = game.clickTile(idx, rightClick);
                if (gameEnded) {
                    dropPressedTiles.clear();
                }
            }
        }
    }
    else if (event.type == sf::Event::MouseButtonReleased) {
        isMouseHeld = false;
        dropPressedTiles.clear();
    }
}


void handleSpacebarHoldRelease2(const sf::Event& event, MinesweeperGame& game, bool& spacebarHeld,
    std::unordered_set<int>& dropPressedTiles, const sf::RenderWindow& window, int offsetX, int offsetY) {

    if (game.isGameOver()) return;

    int tileOffsetY = static_cast<int>(game.getTileSize() * 2.75f);
    sf::Vector2i mousePos = sf::Mouse::getPosition(window);

    int boardLeft = offsetX;
    int boardTop = (offsetY == 0) ? tileOffsetY : offsetY;
    int boardRight = boardLeft + game.getWidth() * game.getTileSize();
    int boardBottom = boardTop + game.getHeight() * game.getTileSize();

    bool inBounds = (mousePos.x >= boardLeft && mousePos.x < boardRight &&
        mousePos.y >= boardTop && mousePos.y < boardBottom);

    if (!inBounds) {
        dropPressedTiles.clear();
        return;
    }

    int x = (mousePos.x - offsetX) / game.getTileSize();
    int y = (offsetY == 0)
        ? (mousePos.y - tileOffsetY) / game.getTileSize()
        : (mousePos.y - offsetY) / game.getTileSize();
    int idx = y * game.getWidth() + x;

    if (idx < 0 || idx >= game.getBoardSize()) {
        dropPressedTiles.clear();
        return;
    }

    if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Space && !spacebarHeld) {
        spacebarHeld = true;
        dropPressedTiles.clear();

        // Visual feedback
        if (game.isRevealed(idx) && game.getCellValue(idx) > 0) {
            int row = idx / game.getWidth();
            int col = idx % game.getWidth();

            for (int dr = -1; dr <= 1; ++dr) {
                for (int dc = -1; dc <= 1; ++dc) {
                    if (dr == 0 && dc == 0) continue;

                    int nr = row + dr;
                    int nc = col + dc;
                    if (nr >= 0 && nr < game.getHeight() && nc >= 0 && nc < game.getWidth()) {
                        int nidx = nr * game.getWidth() + nc;
                        if (!game.isRevealed(nidx) && !game.isFlagged(nidx)) {
                            dropPressedTiles.insert(nidx);
                        }
                    }
                }
            }
        }
        else if (!game.isRevealed(idx)) {
            dropPressedTiles.insert(idx);
        }

        // === Trigger action on press ===
        if (!game.isRevealed(idx)) {
            game.toggleFlag(idx);
        }
        else if (game.getCellValue(idx) > 0) {
            game.quickReveal(idx);
        }
    }

    else if (event.type == sf::Event::KeyReleased && event.key.code == sf::Keyboard::Space) {
        spacebarHeld = false;
        dropPressedTiles.clear();  // Clear hover highlight
    }
}

