#pragma once

#include "State.hpp"
#include <cstddef>

std::size_t spawnTraffic(State &gs, std::size_t count);

bool spawnIncomingAircraft(State &gs);

void updateTraffic(State &gs, float deltaTime);