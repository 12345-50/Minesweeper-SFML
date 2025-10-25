#ifndef SETTINGS_H
#define SETTINGS_H

#include <SFML/Graphics.hpp>
#include <optional>


struct GameSettings {
    int tileSize = 64;
    bool vsyncEnabled = true;
    float brightness = 1.0f;  // 1.0 = normal, <1 = darker, >1 = brighter
    bool strictConfirm = false;
};

void saveSettingsToFile(const GameSettings& settings, const std::string& filename);
GameSettings loadSettingsFromFile(const std::string& filename);
sf::Color getBrightnessAdjustedColor(float baseR, float baseG, float baseB, float brightness);

std::optional<GameSettings> runSettingsPage(sf::RenderWindow& window, sf::Font& font, const GameSettings& currentSettings);

#endif
