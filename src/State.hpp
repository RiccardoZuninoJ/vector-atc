#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <optional>
#include <cstddef>

#include "Aircraft.hpp"

struct State
{
    sf::RenderWindow window;
    sf::View view;
    sf::Font font;
    std::vector<Aircraft> aircrafts;
    std::optional<std::size_t> selectedAircraft;
    bool showHistory = true;
    bool showPrediction = true;
    bool showVerticalProfile = false;
    bool paused = false;
    float zoomLevel = 1.f;

    float trafficSpawnElapsed = 0.f;
    float trafficSpawnInterval = 0.f;

    bool isPanning = false;
    sf::Vector2i lastMousePosition{0, 0};

    State(unsigned w, unsigned h, std::string title);
};