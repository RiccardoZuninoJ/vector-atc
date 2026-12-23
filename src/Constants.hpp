#pragma once

#include <SFML/Graphics.hpp>
#include <cstddef>

// Colors
inline const sf::Color GRAY(128, 128, 128, 255);
inline const sf::Color RADAR_BACKGROUND(8, 20, 16);
inline const sf::Color RADAR_GRID(27, 52, 42);
inline const sf::Color RADAR_PRIMARY(101, 234, 164);
inline const sf::Color RADAR_WARNING(255, 192, 105);
inline const sf::Color RADAR_CONFLICT(255,  85, 85);

//Settings
inline constexpr float HISTORY_INTERVAL = 15.f;
inline constexpr std::size_t MAX_HISTORY_POINTS = 6;
inline constexpr float PREDICTION_MINUTES = 3.f;

inline constexpr float UNITS_PER_NM = 8.f; 
inline constexpr float TIME_SCALE = 10.f; // Time simulation

// Zoom
inline constexpr float MIN_ZOOM = 0.5f;
inline constexpr float MAX_ZOOM = 5.f;
inline constexpr float ZOOM_STEP = 1.1f;

// Altitude limits
inline constexpr float MIN_ALTITUDE = 0.f;
inline constexpr float MAX_ALTITUDE = 30000.f;

// GUI panel height
inline constexpr float GUI_PANEL_HEIGHT = 75.f;

//Traffic generation
inline constexpr std::size_t INITIAL_AIRCRAFT_COUNT = 4;
inline constexpr std::size_t MAX_AIRCRAFT_COUNT = 30;

inline constexpr float MIN_SPAWN_INTERVAL = 60.f;
inline constexpr float MAX_SPAWN_INTERVAL = 180.f;

inline constexpr float MIN_SPAWN_SPEED = 180.f;
inline constexpr float MAX_SPAWN_SPEED = 300.f;

inline constexpr float MIN_SPAWN_ALTITUDE = 5000.f;
inline constexpr float MAX_SPAWN_ALTITUDE = 20000.f;

inline constexpr float AIRSPACE_RADIUS = 320.f;
inline constexpr float INITIAL_SPAWN_RADIUS = 200.f;

inline constexpr float MIN_SPAWN_DISTANCE = 5.f * UNITS_PER_NM;
inline constexpr std::size_t MAX_SPAWN_ATTEMPTS = 200;

//Conflict detection
inline constexpr float MIN_HORIZONTAL_SEPARATION = 5.f * UNITS_PER_NM;
inline constexpr float MIN_VERTICAL_SEPARATION = 1000.f;

inline constexpr float CONFLICT_PREDICTION_TIME = PREDICTION_MINUTES * 60.f;
