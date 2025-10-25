// settings.cpp
#include "settings.h"
#include <sstream>
#include <fstream>

void saveSettingsToFile(const GameSettings& settings, const std::string& filename) {
    std::ofstream out(filename);
    if (!out) return;

    out << settings.tileSize << '\n'
        << settings.vsyncEnabled << '\n'
        << settings.brightness << '\n'
        << settings.strictConfirm << '\n';
}

GameSettings loadSettingsFromFile(const std::string& filename) {
    GameSettings settings;  // default

    std::ifstream in(filename);
    if (!in) return settings; // return default if file missing

    in >> settings.tileSize;
    in >> settings.vsyncEnabled;
    in >> settings.brightness;
    in >> settings.strictConfirm;

    return settings;
}

sf::Color getBrightnessAdjustedColor(float baseR, float baseG, float baseB, float brightness) {
    return sf::Color(
        static_cast<sf::Uint8>(std::clamp(baseR * brightness, 0.f, 255.f)),
        static_cast<sf::Uint8>(std::clamp(baseG * brightness, 0.f, 255.f)),
        static_cast<sf::Uint8>(std::clamp(baseB * brightness, 0.f, 255.f))
    );
}

std::optional<GameSettings> runSettingsPage(sf::RenderWindow& window, sf::Font& font, const GameSettings& currentSettings) {
    GameSettings newSettings = currentSettings;

    float tileSize = static_cast<float>(currentSettings.tileSize);
    float characterSize = tileSize * 0.6f;
    float margin = tileSize * 0.3f;

    sf::RectangleShape background(sf::Vector2f(window.getSize()));
    background.setFillColor(getBrightnessAdjustedColor(120.f, 180.f, 140.f, currentSettings.brightness));

    // Labels
    sf::Text titleText("Settings", font, static_cast<unsigned int>(characterSize * 1.5f));
    titleText.setFillColor(sf::Color::Black);
    sf::FloatRect titleBounds = titleText.getLocalBounds();
    titleText.setOrigin(titleBounds.left + titleBounds.width / 2.f, titleBounds.top + titleBounds.height / 2.f);
    titleText.setPosition(window.getSize().x / 2.f, margin + titleBounds.height / 2.f);

    sf::Text tileLabel("Tile Size", font, static_cast<unsigned int>(characterSize));
    tileLabel.setFillColor(sf::Color::Black);
    tileLabel.setPosition(margin, titleText.getPosition().y + tileSize);

    sf::Text brightnessLabel("Brightness", font, static_cast<unsigned int>(characterSize));
    brightnessLabel.setFillColor(sf::Color::Black);
    brightnessLabel.setPosition(margin, tileLabel.getPosition().y + tileSize);

    // Tile size slider
    int tileMin = 24, tileMax = 96;
    sf::RectangleShape tileSliderTrack(sf::Vector2f(tileSize * 4.f, tileSize * 0.1f));
    tileSliderTrack.setFillColor(sf::Color::Black);
    tileSliderTrack.setPosition(window.getSize().x / 2.f, tileLabel.getPosition().y + characterSize / 2.f);

    sf::RectangleShape tileSliderHandle(sf::Vector2f(tileSize * 0.2f, tileSize * 0.4f));
    tileSliderHandle.setFillColor(getBrightnessAdjustedColor(100.f, 100.f, 100.f, currentSettings.brightness));
    tileSliderHandle.setOutlineColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));
    tileSliderHandle.setOutlineThickness(2.f);
    tileSliderHandle.setOrigin(tileSliderHandle.getSize().x / 2.f, tileSliderHandle.getSize().y / 2.f);

    // Brightness slider
    sf::RectangleShape brightnessSliderTrack(sf::Vector2f(tileSize * 4.f, tileSize * 0.1f));
    brightnessSliderTrack.setFillColor(sf::Color::Black);
    brightnessSliderTrack.setPosition(window.getSize().x / 2.f, brightnessLabel.getPosition().y + characterSize / 2.f);

    sf::RectangleShape brightnessSliderHandle(sf::Vector2f(tileSize * 0.2f, tileSize * 0.4f));
    brightnessSliderHandle.setFillColor(getBrightnessAdjustedColor(100.f, 100.f, 100.f, currentSettings.brightness));
    brightnessSliderHandle.setOutlineColor(getBrightnessAdjustedColor(255.f, 255.f, 255.f, currentSettings.brightness));
    brightnessSliderHandle.setOutlineThickness(2.f);
    brightnessSliderHandle.setOrigin(brightnessSliderHandle.getSize().x / 2.f, brightnessSliderHandle.getSize().y / 2.f);



    // Confirm button
    sf::RectangleShape confirmButton(sf::Vector2f(tileSize * 4.0f, tileSize * 1.0f));
    confirmButton.setFillColor(getBrightnessAdjustedColor(200.f, 200.f, 200.f, currentSettings.brightness));
    confirmButton.setPosition((window.getSize().x - confirmButton.getSize().x) / 2.f, window.getSize().y - tileSize * 1.2f);
    confirmButton.setOutlineColor(sf::Color::Black);
    confirmButton.setOutlineThickness(2);

    sf::Text confirmText("Confirm", font, static_cast<unsigned int>(characterSize));
    confirmText.setFillColor(sf::Color::Black);
    sf::FloatRect ctBounds = confirmText.getLocalBounds();
    confirmText.setOrigin(ctBounds.left + ctBounds.width / 2.f, ctBounds.top + ctBounds.height / 2.f);
    confirmText.setPosition(
        confirmButton.getPosition().x + confirmButton.getSize().x / 2.f,
        confirmButton.getPosition().y + confirmButton.getSize().y / 2.f
    );

    // VSync UI (positioned later)
    sf::Text vsyncLabel("V-Sync", font, static_cast<unsigned int>(characterSize));
    vsyncLabel.setFillColor(sf::Color::Black);
    vsyncLabel.setPosition(margin, brightnessLabel.getPosition().y + tileSize);

    sf::RectangleShape vsyncBox(sf::Vector2f(tileSize * 0.5f, tileSize * 0.5f));
    vsyncBox.setOutlineColor(sf::Color::Black);
    vsyncBox.setOutlineThickness(2);
    vsyncBox.setFillColor(currentSettings.vsyncEnabled ? getBrightnessAdjustedColor(0.f, 255.f, 0.f, currentSettings.brightness) : sf::Color::Transparent);

    // Strict Confirm toggle (like vsync)
    sf::Text strictLabel("Pressed to Confirm", font, static_cast<unsigned int>(characterSize));
    strictLabel.setFillColor(sf::Color::Black);
    strictLabel.setPosition(margin, vsyncLabel.getPosition().y + tileSize);

    sf::RectangleShape strictBox(sf::Vector2f(tileSize * 0.5f, tileSize * 0.5f));
    strictBox.setOutlineColor(sf::Color::Black);
    strictBox.setOutlineThickness(2);
    strictBox.setFillColor(currentSettings.strictConfirm ? getBrightnessAdjustedColor(0.f, 255.f, 0.f, currentSettings.brightness) : sf::Color::Transparent);

    auto valueToX = [](int value, int min, int max, float length) -> float {
        return (float)(value - min) / (max - min) * length;
        };
    auto xToValue = [](float x, int min, int max, float length) -> int {
        return min + (int)((x / length) * (max - min));
        };

    bool draggingTile = false;
    bool draggingBrightness = false;

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) return std::nullopt;

            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mouse = window.mapPixelToCoords({ event.mouseButton.x, event.mouseButton.y });
                sf::FloatRect tileSliderHitbox = tileSliderTrack.getGlobalBounds();
                tileSliderHitbox.top -= tileSize * 0.3f;
                tileSliderHitbox.height += tileSize * 0.6f;
                if (tileSliderHitbox.contains(mouse)) {
                    draggingTile = true;
                    float dx = std::clamp(mouse.x - tileSliderTrack.getPosition().x, 0.f, tileSliderTrack.getSize().x);
                    newSettings.tileSize = xToValue(dx, tileMin, tileMax, tileSliderTrack.getSize().x);
                }
                sf::FloatRect brightnessHitbox = brightnessSliderTrack.getGlobalBounds();
                brightnessHitbox.top -= tileSize * 0.3f;
                brightnessHitbox.height += tileSize * 0.6f;
                if (brightnessHitbox.contains(mouse)) {
                    draggingBrightness = true;
                    float dx = std::clamp(mouse.x - brightnessSliderTrack.getPosition().x, 0.f, brightnessSliderTrack.getSize().x);
                    newSettings.brightness = 0.5f + (dx / brightnessSliderTrack.getSize().x) * 0.7f;
                }
                if (vsyncBox.getGlobalBounds().contains(mouse)) {
                    newSettings.vsyncEnabled = !newSettings.vsyncEnabled;
                    vsyncBox.setFillColor(newSettings.vsyncEnabled ? sf::Color::Green : sf::Color::Transparent);
                }
                if (strictBox.getGlobalBounds().contains(mouse)) {
                    newSettings.strictConfirm = !newSettings.strictConfirm;
                    strictBox.setFillColor(newSettings.strictConfirm ? sf::Color::Green : sf::Color::Transparent);
                }
                if (confirmButton.getGlobalBounds().contains(mouse)) return newSettings;
            }
            if (event.type == sf::Event::MouseButtonReleased) draggingTile = draggingBrightness = false;
            if (event.type == sf::Event::MouseMoved) {
                sf::Vector2f mouse = window.mapPixelToCoords({ event.mouseMove.x, event.mouseMove.y });
                if (draggingTile) {
                    float dx = std::clamp(mouse.x - tileSliderTrack.getPosition().x, 0.f, tileSliderTrack.getSize().x);
                    newSettings.tileSize = xToValue(dx, tileMin, tileMax, tileSliderTrack.getSize().x);
                }
                if (draggingBrightness) {
                    float dx = std::clamp(mouse.x - brightnessSliderTrack.getPosition().x, 0.f, brightnessSliderTrack.getSize().x);
                    newSettings.brightness = 0.5f + (dx / brightnessSliderTrack.getSize().x) * 0.7f;
                }
            }
        }

        // Slider handles
        tileSliderHandle.setPosition(tileSliderTrack.getPosition().x + valueToX(newSettings.tileSize, tileMin, tileMax, tileSliderTrack.getSize().x), tileSliderTrack.getPosition().y);
        brightnessSliderHandle.setPosition(
            brightnessSliderTrack.getPosition().x + ((newSettings.brightness - 0.5f) / 0.7f) * brightnessSliderTrack.getSize().x,
            brightnessSliderTrack.getPosition().y
        );

        // Value texts
        sf::Text tileValueText(std::to_string(newSettings.tileSize), font, characterSize);
        tileValueText.setFillColor(sf::Color::Black);
        sf::FloatRect tileValBounds = tileValueText.getLocalBounds();
        tileValueText.setOrigin(0.f, tileValBounds.top + tileValBounds.height / 2.f);
        tileValueText.setPosition(tileSliderTrack.getPosition().x + tileSliderTrack.getSize().x + margin,
            tileSliderTrack.getPosition().y);

        std::ostringstream brightnessSS;
        brightnessSS.precision(2);
        brightnessSS << std::fixed << newSettings.brightness;
        sf::Text brightnessValueText(brightnessSS.str(), font, characterSize);
        brightnessValueText.setFillColor(sf::Color::Black);
        sf::FloatRect brightValBounds = brightnessValueText.getLocalBounds();
        brightnessValueText.setOrigin(0.f, brightValBounds.top + brightValBounds.height / 2.f);
        brightnessValueText.setPosition(brightnessSliderTrack.getPosition().x + brightnessSliderTrack.getSize().x + margin,
            brightnessSliderTrack.getPosition().y);

        // Align VSync to tileValueText
        sf::FloatRect vsyncBounds = vsyncLabel.getLocalBounds();
        vsyncBox.setPosition(tileValueText.getPosition().x, brightnessSliderTrack.getPosition().y + tileSize);
        strictBox.setPosition(tileValueText.getPosition().x, vsyncBox.getPosition().y + tileSize);

        window.clear();
        window.draw(background);
        window.draw(titleText);
        window.draw(tileLabel);
        window.draw(tileSliderTrack);
        window.draw(tileSliderHandle);
        window.draw(tileValueText);
        window.draw(brightnessLabel);
        window.draw(brightnessSliderTrack);
        window.draw(brightnessSliderHandle);
        window.draw(brightnessValueText);
        window.draw(vsyncLabel);
        window.draw(vsyncBox);
        window.draw(confirmButton);
        window.draw(confirmText);
        window.draw(strictLabel);
        window.draw(strictBox);
        window.display();
    }

    return std::nullopt;
}