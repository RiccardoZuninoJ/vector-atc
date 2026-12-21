#include "Traffic.hpp"
#include "Constants.hpp"

#include <random>
#include <array>
#include <algorithm>
#include <cmath>
#include <string>

namespace {
    std::mt19937 rng{std::random_device{}()};

    float randomFloat(float min, float max){
        std::uniform_real_distribution<float> distribution(min, max);
        return distribution(rng);
    }

    int randomInt(int min, int max){
        std::uniform_int_distribution<int> distribution(min, max);
        return distribution(rng);
    }

    std::string generateCallsign(){
        const std::array<std::string, 6> airlines = {
            "AZA", "BAW", "DLH", "RYR", "EZY", "AFR"
        };

        const int airlineIndex = randomInt(0, static_cast<int>(airlines.size()) - 1);

        return airlines[airlineIndex] + std::to_string(randomInt(100, 999));
    }

    sf::Vector2f generatePosition(){
        const float angle = sf::degrees(randomFloat(0.f, 360.f)).asRadians();

        const float radius = INITIAL_SPAWN_RADIUS * std::sqrt(randomFloat(0.f, 1.f));

        return {
            radius * std::cos(angle),
            radius * std::sin(angle)
        };
    }

    sf::Vector2f generateEntryPosition(){
        const float angle = sf::degrees(randomFloat(0.f, 360.f)).asRadians();

        return {
            AIRSPACE_RADIUS * std::cos(angle),
            AIRSPACE_RADIUS * std::sin(angle)
        };
    }

    float generateInboundHeading(sf::Vector2f position){
        const sf::Vector2f direction = -position;
        const float radians = std::atan2(direction.x, -direction.y);

        float heading = sf::radians(radians).asDegrees();

        heading += randomFloat(-30.f, 30.f);

        return std::fmod(heading + 360.f, 360.f);
    }

    Aircraft generateAircraft(bool incoming){
        const sf::Vector2f position = incoming ? generateEntryPosition() : generatePosition();
        const float heading = incoming ? generateInboundHeading(position) : randomFloat(0.f, 360.f);

        return Aircraft{
            generateCallsign(),
            position,
            heading,
            randomFloat(MIN_SPAWN_SPEED, MAX_SPAWN_SPEED),
            randomFloat(MIN_SPAWN_ALTITUDE, MAX_SPAWN_ALTITUDE)
        };
    }

    bool isValidSpawn(const State &gs, const Aircraft &candidate){
        for(const Aircraft &ac : gs.aircrafts){
            if(ac.callsign == candidate.callsign){
                return false;
            }
            const sf::Vector2f difference = candidate.position - ac.position;
            const float distanceSquared = difference.x * difference.x + difference.y * difference.y;

            if(distanceSquared < MIN_SPAWN_DISTANCE * MIN_SPAWN_DISTANCE){
                return false;
            }
        }

        return true;
    }

    std::size_t spawnAircrafts(State &gs, std::size_t count, bool incoming){
        std::size_t generated = 0;
        std::size_t attempts = 0;

        while(generated < count && gs.aircrafts.size() < MAX_AIRCRAFT_COUNT && attempts < MAX_SPAWN_ATTEMPTS){
            ++attempts;
            Aircraft candidate = generateAircraft(incoming);

            if(!isValidSpawn(gs, candidate))
                continue;
            
            gs.aircrafts.push_back(candidate);
            ++generated;
        }
        return generated;
    }

    bool isOutsideAirspace(const Aircraft &ac){
        const float distanceSquared = ac.position.x * ac.position.x + ac.position.y * ac.position.y;

        return distanceSquared > AIRSPACE_RADIUS * AIRSPACE_RADIUS;
    }

    void removeOutsideAircrafts(State &gs){
        std::size_t i = 0;
        while(i < gs.aircrafts.size()){
            if(!isOutsideAirspace(gs.aircrafts[i])){
                ++i;
                continue;
            }

            if(gs.selectedAircraft.has_value()){
                if(*gs.selectedAircraft == i){
                    gs.selectedAircraft.reset();
                }
                else if(*gs.selectedAircraft > i){
                    --(*gs.selectedAircraft);
                }
            }
            gs.aircrafts.erase(gs.aircrafts.begin() + i);
        }
    }
}

std::size_t spawnTraffic(State &gs, std::size_t count){
    return spawnAircrafts(gs, count, false);
}

bool spawnIncomingAircraft(State &gs){
    return spawnAircrafts(gs, 1, true) == 1;
}

void updateTraffic(State &gs, float deltaTime){
    if(gs.paused)
        return;
    
    removeOutsideAircrafts(gs);
    
    if(gs.trafficSpawnInterval <= 0.f){
        gs.trafficSpawnInterval = randomFloat(MIN_SPAWN_INTERVAL, MAX_SPAWN_INTERVAL);
    }

    gs.trafficSpawnElapsed += deltaTime * TIME_SCALE;

    if(gs.trafficSpawnElapsed < gs.trafficSpawnInterval){
        return;        
    }

    spawnIncomingAircraft(gs);

    gs.trafficSpawnElapsed = 0.f;

    gs.trafficSpawnInterval = randomFloat(MIN_SPAWN_INTERVAL, MAX_SPAWN_INTERVAL);

}