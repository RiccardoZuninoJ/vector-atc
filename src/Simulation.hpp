#pragma once

#include "State.hpp"

#include <string>

void updateSimulation(State &gs, float deltaTime);

sf::Vector2f getHorizontalVelocity(const Aircraft &ac);

std::string getVerticalStatus(const Aircraft &ac);
