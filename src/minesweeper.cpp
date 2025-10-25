#include "minesweeper.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <random>
#include <cstdlib>
#include <ctime>
#include <sstream>
#include <queue>
#include <numeric>

MinesweeperGame::MinesweeperGame()
    : width_(0), height_(0), boardSize_(0), mineCount_(0), flagCount_(0), tileSize_(0), cellsLeft_(0), gameOver_(false), win_(false), topBarRatio_(0.f) {
}

MinesweeperGame::MinesweeperGame(int width, int height, int mines, int tileSize, float topBarRatio) {
    initialize(width, height, mines, tileSize, topBarRatio);
}

void MinesweeperGame::initialize(int width, int height, int mines, int tileSize, float topBarRatio) {
    width_ = width;
    height_ = height;
    boardSize_ = width_ * height_;
    mineCount_ = mines;
    tileSize_ = tileSize;
    topBarRatio_ = topBarRatio;

    board_.assign(boardSize_, 0);
    revealed_.assign(boardSize_, false);
    flagged_.assign(boardSize_, false);

    flagCount_ = 0;
    cellsLeft_ = boardSize_ - mineCount_;
    gameOver_ = false;
    win_ = false;

    generateMinefield();
    calculateAdjacentMines();
}


void MinesweeperGame::reset() {
    initialize(width_, height_, mineCount_, tileSize_, topBarRatio_);
}

void MinesweeperGame::revealAll() {
    revealed_.assign(boardSize_, true);
}

void MinesweeperGame::setGameOver(bool val) { gameOver_ = val; }

void MinesweeperGame::setCellsLeft(int val) { cellsLeft_ = val; }

void MinesweeperGame::setTileSize(int val) { tileSize_ = val; }

void MinesweeperGame::toggleFlag(int index) {
    if (index < 0 || index >= (int)flagged_.size()) return;
    flagged_[index] = !flagged_[index];
    flagCount_ += flagged_[index] ? 1 : -1;
}

bool MinesweeperGame::clickTile(int index, bool rightClick) {
    if (index < 0 || index >= static_cast<int>(boardSize_) || gameOver_)
        return false;

    if (rightClick) {
        if (!revealed_[index]) {
            if (flagged_[index]) {
                flagged_[index] = false;
                flagCount_--;
            }
            else {
                flagged_[index] = true;
                flagCount_++;
            }
        }
    }
    else {
        if (flagged_[index])
            return false;

        if (revealed_[index]) {
            bool gameEnded = quickReveal(index);
            return gameEnded;
        }

        if (board_[index] == -1) {
            triggerGameOver();
            return true;
        }

        int newlyRevealed = revealCell(index);
        cellsLeft_ -= newlyRevealed;

        if (cellsLeft_ == 0) {
            gameOver_ = true;
            win_ = true;
        }
    }
    return false;
}


bool MinesweeperGame::quickReveal(int index) {
    if (index < 0 || index >= static_cast<int>(boardSize_) || !revealed_[index])
        return false;

    int row = index / width_;
    int col = index % width_;

    static constexpr int dx[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };
    static constexpr int dy[8] = { -1, 0, 1, -1, 1, -1, 0, 1 };

    int actualFlags = 0;
    for (int d = 0; d < 8; ++d) {
        int nr = row + dx[d];
        int nc = col + dy[d];
        if (nr >= 0 && nr < height_ && nc >= 0 && nc < width_) {
            int nidx = nr * width_ + nc;
            if (flagged_[nidx]) actualFlags++;
        }
    }

    if (actualFlags != board_[index]) return false;

    for (int d = 0; d < 8; ++d) {
        int nr = row + dx[d];
        int nc = col + dy[d];
        if (nr >= 0 && nr < height_ && nc >= 0 && nc < width_) {
            int nidx = nr * width_ + nc;
            if (!flagged_[nidx] && !revealed_[nidx]) {
                if (board_[nidx] == -1) {
                    triggerGameOver();
                    return true;
                }
                else {
                    int newlyRevealed = revealCell(nidx);
                    cellsLeft_ -= newlyRevealed;
                }
            }
        }
    }

    if (cellsLeft_ == 0) {
        gameOver_ = true;
        win_ = true;
    }

    return false;
}


int MinesweeperGame::getCellValue(int index) const {
    if (index < 0 || index >= static_cast<int>(boardSize_))
        return 0;
    return board_[index];
}

bool MinesweeperGame::isRevealed(int index) const {
    if (index < 0 || index >= static_cast<int>(boardSize_))
        return false;
    return revealed_[index];
}

bool MinesweeperGame::isFlagged(int index) const {
    if (index < 0 || index >= static_cast<int>(boardSize_))
        return false;
    return flagged_[index];
}


void MinesweeperGame::generateMinefield() {
    std::vector<int> positions(boardSize_);
    std::iota(positions.begin(), positions.end(), 0);

    std::shuffle(positions.begin(), positions.end(), std::mt19937{ std::random_device{}() });

    for (int i = 0; i < mineCount_; ++i) {
        board_[positions[i]] = -1;
    }
}


void MinesweeperGame::calculateAdjacentMines() {
    constexpr int directions[8][2] = {
        {-1, -1}, {-1, 0}, {-1, 1},
        {0, -1},           {0, 1},
        {1, -1},  {1, 0},  {1, 1}
    };

    for (int i = 0; i < static_cast<int>(boardSize_); ++i) {
        if (board_[i] == -1) continue;

        int row = i / width_;
        int col = i % width_;
        int count = 0;

        for (const auto& [dr, dc] : directions) {
            int nr = row + dr;
            int nc = col + dc;
            if (nr >= 0 && nr < height_ && nc >= 0 && nc < width_) {
                if (board_[nr * width_ + nc] == -1) count++;
            }
        }
        board_[i] = count;
    }
}



int MinesweeperGame::revealCell(int index) {
    if (index < 0 || index >= static_cast<int>(boardSize_) || revealed_[index])
        return 0;

    std::queue<int> toReveal;
    toReveal.push(index);
    int revealedCount = 0;

    constexpr int dx[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };
    constexpr int dy[8] = { -1, 0, 1, -1, 1, -1, 0, 1 };

    while (!toReveal.empty()) {
        int curr = toReveal.front();
        toReveal.pop();

        if (revealed_[curr]) continue;

        revealed_[curr] = true;
        ++revealedCount;

        if (board_[curr] == 0) {
            int row = curr / width_;
            int col = curr % width_;

            for (int d = 0; d < 8; ++d) {
                int nr = row + dx[d];
                int nc = col + dy[d];
                if (nr >= 0 && nr < height_ && nc >= 0 && nc < width_) {
                    int nidx = nr * width_ + nc;
                    if (!revealed_[nidx] && board_[nidx] != -1) {
                        toReveal.push(nidx);
                    }
                }
            }
        }
    }

    return revealedCount;
}

void MinesweeperGame::triggerGameOver() {
    std::fill(revealed_.begin(), revealed_.end(), true);
    gameOver_ = true;
    win_ = false;
}


