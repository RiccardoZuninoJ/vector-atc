#include "Simulation.hpp"
#include "Constants.hpp"

#include <SFML/System/Angle.hpp>
#include <cmath>

std::string getVerticalStatus(const Aircraft &ac){
    if(ac.altitude < ac.targetAltitude){
        return "CLB";
    }
    if(ac.altitude > ac.targetAltitude){
        return "DES";
    }
    return "LVL";
}


void updateAltitude(Aircraft &aircraft, float deltaTime){
    const float difference = aircraft.targetAltitude - aircraft.altitude;

    const float maxChange = aircraft.vSpeed / 60.f * deltaTime * TIME_SCALE; // Convert vSpeed from feet per minute to feet per second

    if(std::abs(difference) <= std::abs(maxChange)){
        aircraft.altitude = aircraft.targetAltitude;
    } else {
        aircraft.altitude += (difference > 0 ? maxChange : -maxChange);
    }
}

sf::Vector2f getHorizontalVelocity(const Aircraft &ac){
    const float radians = sf::degrees(ac.heading).asRadians();

    const float speedPerSecond = ac.speed / 3600.f * UNITS_PER_NM;

    return {
        std::sin(radians) * speedPerSecond,
        -std::cos(radians) * speedPerSecond
    };
}

void updateHistory(Aircraft &ac, float deltaTime){
    ac.historyElapsed += deltaTime * TIME_SCALE;
    if(ac.historyElapsed >= HISTORY_INTERVAL){
        ac.history.push_back(ac.position);
        ac.historyElapsed = std::fmod(ac.historyElapsed, HISTORY_INTERVAL);
        
        if(ac.history.size() > MAX_HISTORY_POINTS){
            ac.history.pop_front();
        }
    }
}

void updateAircraft(Aircraft &aircraft, float deltaTime)
{
    sf::Vector2f velocity = getHorizontalVelocity(aircraft);

    aircraft.position = aircraft.position + velocity * deltaTime * TIME_SCALE;

    updateAltitude(aircraft, deltaTime);

    updateHistory(aircraft, deltaTime);
}

void updateSimulation(State &gs, float deltaTime){
    if(gs.paused){
        return;
    }
    for(Aircraft &ac : gs.aircrafts){
        updateAircraft(ac, deltaTime);
    }
}
