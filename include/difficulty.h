#ifndef DIFFICULTY_H
#define DIFFICULTY_H

#include <string>
#include <SFML/Graphics.hpp>

enum class GameDifficulty {
    Easy,
    Medium,
    Hard,
    Custom
};

class DifficultyOption {
public:
    DifficultyOption() = default;
    DifficultyOption(const std::string& name, int width, int height, int mines, GameDifficulty type = GameDifficulty::Custom);

    // Getters
    const std::string& getName() const;
    int getWidth() const;
    int getHeight() const;
    int getMines() const;
    GameDifficulty getType() const;

    // Setters if needed
    void setName(const std::string& name);
    void setWidth(int width);
    void setHeight(int height);
    void setMines(int mines);
    void setType(GameDifficulty type);

    // Visual elements public (since SFML shapes/text are meant to be modified directly)
    sf::RectangleShape box;
    sf::Text nameText;
    sf::Text widthText;
    sf::Text heightText;
    sf::Text minesText;

private:
    std::string name_;
    int width_ = 0;
    int height_ = 0;
    int mines_ = 0;
    GameDifficulty difficultyType_ = GameDifficulty::Custom;
};

void initializeDifficultyOptions(std::vector<DifficultyOption>& options, const sf::Font& font, const sf::Vector2f& popupPos, const sf::Vector2f& popupSize, int tileSize);
void initializeDifficultyOptionsForRFR(std::vector<DifficultyOption>& options, const sf::Font& font, sf::Vector2f popupPos, sf::Vector2f popupSize, int tileSize);

#endif // DIFFICULTY_H
