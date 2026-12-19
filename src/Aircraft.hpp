#pragma once

#include <SFML/System/Vector2.hpp>
#include <deque>
#include <string>

// Aircraft struct
struct Aircraft {
    std::string callsign;
    sf::Vector2f position;
    float heading;
    float speed;
    float altitude;

    float targetAltitude = altitude;
    float vSpeed = 1500.f; // Vertical speed in feet per minute

    std::deque<sf::Vector2f> history;
    float historyElapsed = 0.f;
};