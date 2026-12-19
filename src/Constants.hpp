#pragma once

#include <SFML/Graphics.hpp>
#include <cstddef>

// Colors
const sf::Color GRAY(128, 128, 128, 255);
const sf::Color RADAR_BACKGROUND(8, 20, 16);
const sf::Color RADAR_GRID(27, 52, 42);
const sf::Color RADAR_PRIMARY(101, 234, 164);
const sf::Color RADAR_WARNING(255, 192, 105);
const sf::Color RADAR_CONFLICT(255,  85, 85);

//Settings
const float HISTORY_INTERVAL = 15.f;
const std::size_t MAX_HISTORY_POINTS = 6;
const float PREDICTION_MINUTES = 3.f;

const float UNITS_PER_NM = 8.f; 
const float TIME_SCALE = 10.f; // Time simulation

// Zoom
const float MIN_ZOOM = 0.5f;
const float MAX_ZOOM = 5.f;
const float ZOOM_STEP = 1.1f;

// Altitude limits
const float MIN_ALTITUDE = 0.f;
const float MAX_ALTITUDE = 30000.f;

// GUI panel height
const float GUI_PANEL_HEIGHT = 75.f;