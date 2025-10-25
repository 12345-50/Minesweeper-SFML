#ifndef MINESWEEPER_H
#define MINESWEEPER_H

#include <vector>


class MinesweeperGame {
public:
    MinesweeperGame();
    MinesweeperGame(int width, int height, int mines, int tileSize, float topBarRatio);

    void initialize(int width, int height, int mines, int tileSize, float topBarRatio);
    void reset();
    // Reveal all cells (e.g., on game over)
    void revealAll();
    void setGameOver(bool val);
    void setCellsLeft(int val);
    void toggleFlag(int index);
    void setTileSize(int val);

    // Returns true if game ends (game over triggered)
    bool clickTile(int index, bool rightClick);

    // Quick reveal neighboring tiles if flags match number
    bool quickReveal(int index);

    // Accessors
    int getWidth() const { return width_; }
    int getHeight() const { return height_; }
    int getMineCount() const { return mineCount_; }
    int getFlagCount() const { return flagCount_; }
    int getCellsLeft() const { return cellsLeft_; }
    int getTileSize() const { return tileSize_; }
    int getBoardSize() const { return boardSize_; }
    float getTopBarRatio() const { return topBarRatio_; }
    bool isGameOver() const { return gameOver_; }
    bool isWin() const { return win_; }

    // Board state accessors
    int getCellValue(int index) const;    // -1 for mine, 0+ for adjacent mines
    bool isRevealed(int index) const;
    bool isFlagged(int index) const;

private:
    int width_;
    int height_;
    int mineCount_;
    int flagCount_;
    int tileSize_;
    int boardSize_;
    float topBarRatio_;

    int cellsLeft_;  // non-mine cells left to reveal
    bool gameOver_;
    bool win_;

    std::vector<int> board_;      // -1 = mine, else number of adjacent mines
    std::vector<bool> revealed_;
    std::vector<bool> flagged_;

    void generateMinefield();
    void calculateAdjacentMines();
    int revealCell(int index);
    void triggerGameOver();
};
#endif // MINESWEEPER_H