#include "colors.h"
#include "settings.h"

sf::Color getNumberColor(int num, float brightness) {
    switch (num) {
    case 1: return getBrightnessAdjustedColor(0, 0, 255, brightness);         // Blue
    case 2: return getBrightnessAdjustedColor(0, 128, 0, brightness);         // Green
    case 3: return getBrightnessAdjustedColor(255, 0, 0, brightness);         // Red
    case 4: return getBrightnessAdjustedColor(0, 0, 128, brightness);         // Dark Blue
    case 5: return getBrightnessAdjustedColor(128, 0, 0, brightness);         // Maroon
    case 6: return getBrightnessAdjustedColor(0, 128, 128, brightness);       // Teal/Cyan
    case 7: return getBrightnessAdjustedColor(0, 0, 0, brightness);           // Black
    case 8: return getBrightnessAdjustedColor(128, 128, 128, brightness);     // Gray
    default: return getBrightnessAdjustedColor(0, 0, 255, brightness);        // fallback Blue
    }
}