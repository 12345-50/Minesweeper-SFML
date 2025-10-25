// difficulty.cpp
#include "difficulty.h"

DifficultyOption::DifficultyOption(const std::string& name, int width, int height, int mines, GameDifficulty type)
    : name_(name), width_(width), height_(height), mines_(mines), difficultyType_(type) {
}

const std::string& DifficultyOption::getName() const { return name_; }
int DifficultyOption::getWidth() const { return width_; }
int DifficultyOption::getHeight() const { return height_; }
int DifficultyOption::getMines() const { return mines_; }
GameDifficulty DifficultyOption::getType() const { return difficultyType_; }

void DifficultyOption::setName(const std::string& name) { name_ = name; }
void DifficultyOption::setWidth(int width) { width_ = width; }
void DifficultyOption::setHeight(int height) { height_ = height; }
void DifficultyOption::setMines(int mines) { mines_ = mines; }
void DifficultyOption::setType(GameDifficulty type) { difficultyType_ = type; }

void initializeDifficultyOptions(std::vector<DifficultyOption>& options, const sf::Font& font, const sf::Vector2f& popupPos, const sf::Vector2f& popupSize, int tileSize) {
    options.clear();

    float padding = tileSize * 0.3f;
    float startX = popupPos.x + padding;
    float startY = popupPos.y + tileSize * 0.1f;
    float rowHeight = tileSize * 0.9f;

    // Column positions scaled with tileSize
    float colNameX = startX + tileSize * 0.2f;
    float colWidthX = startX + tileSize * 3.0f;
    float colHeightX = startX + tileSize * 4.5f;
    float colMinesX = startX + tileSize * 6.0f;

    auto setupText = [&](sf::Text& text, const std::string& str, float xPos, float yPos) {
        text.setFont(font);
        text.setString(str);
        text.setCharacterSize(static_cast<unsigned int>(tileSize * 0.45f));
        text.setFillColor(sf::Color::Black);
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin(bounds.left, bounds.top);
        text.setPosition(xPos, yPos + (rowHeight - bounds.height) / 2.f);
        };

    auto createOption = [&](const std::string& name, int w, int h, int m, GameDifficulty type, float yOffset, bool isHeader = false) {
        DifficultyOption opt(name, w, h, m, type);

        opt.box.setSize(sf::Vector2f(tileSize * 7.5f, rowHeight));
        opt.box.setPosition(startX, startY + yOffset);
        opt.box.setFillColor(isHeader ? sf::Color(150, 150, 150) : sf::Color(200, 200, 200));
        opt.box.setOutlineColor(sf::Color::Black);
        opt.box.setOutlineThickness(2);

        float posY = startY + yOffset;
        if (isHeader) {
            setupText(opt.nameText, "Difficulty", colNameX, posY);
            setupText(opt.widthText, "Width", colWidthX, posY);
            setupText(opt.heightText, "Height", colHeightX, posY);
            setupText(opt.minesText, "Mines", colMinesX, posY);
        }
        else {
            setupText(opt.nameText, name, colNameX, posY);
            setupText(opt.widthText, name != "Custom" ? std::to_string(w) : "", colWidthX, posY);
            setupText(opt.heightText, name != "Custom" ? std::to_string(h) : "", colHeightX, posY);
            setupText(opt.minesText, name != "Custom" ? std::to_string(m) : "", colMinesX, posY);
        }

        return opt;
        };

    options.push_back(createOption("Difficulty", -1, -1, -1, GameDifficulty::Custom, rowHeight * 0, true));
    options.push_back(createOption("Easy", 9, 9, 10, GameDifficulty::Easy, rowHeight * 1));
    options.push_back(createOption("Medium", 16, 16, 40, GameDifficulty::Medium, rowHeight * 2));
    options.push_back(createOption("Hard", 30, 16, 99, GameDifficulty::Hard, rowHeight * 3));
    options.push_back(createOption("Custom", 0, 0, 0, GameDifficulty::Custom, rowHeight * 4));
}

void initializeDifficultyOptionsForRFR(std::vector<DifficultyOption>& options, const sf::Font& font, sf::Vector2f popupPos, sf::Vector2f popupSize, int tileSize) {
    initializeDifficultyOptions(options, font, popupPos, popupSize, tileSize);  // reuse common setup

    // Modify the custom difficulty box (usually the last option)
    if (!options.empty()) {
        DifficultyOption& custom = options.back();

        // Increase height to 2 tiles high
        sf::Vector2f oldSize = custom.box.getSize();
        custom.box.setSize(sf::Vector2f(oldSize.x, oldSize.y * 2.0f));

        // Adjust nameText and other labels accordingly
        sf::Vector2f center = custom.box.getPosition() + sf::Vector2f(custom.box.getSize().x / 2.f, tileSize * 0.4f);
        custom.nameText.setString("Custom\n(Time)");
        custom.nameText.setOrigin(0.f, 0.f);  // top-left
        // Use same X as first option
        custom.nameText.setPosition(options[1].nameText.getPosition().x, custom.box.getPosition().y + tileSize * 0.2f);

    }
}
