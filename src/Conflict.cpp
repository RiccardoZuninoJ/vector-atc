#include "Conflict.hpp"
#include "Constants.hpp"
#include "Simulation.hpp"

#include <cmath>
#include <cstddef>
#include <algorithm>
#include <array>

namespace{
    bool hasCurrentConflict(const Aircraft &a, const Aircraft &b){
        const sf::Vector2f difference = a.position - b.position;

        const float horizontalSquared = difference.x * difference.x + difference.y * difference.y;

        const float verticalDistance = std::abs(a.altitude - b.altitude);

        return horizontalSquared < MIN_HORIZONTAL_SEPARATION * MIN_HORIZONTAL_SEPARATION
            && verticalDistance < MIN_VERTICAL_SEPARATION;
    }

    float getTimeToTarget(const Aircraft &ac){
        return std::abs(ac.targetAltitude - ac.altitude) / (ac.vSpeed / 60.f);
    }

    float calculateCPATime(const Aircraft &a, const Aircraft &b){
        const sf::Vector2f relativePosition = a.position - b.position;
        const sf::Vector2f relativeVelocity = getHorizontalVelocity(a) - getHorizontalVelocity(b);

        const float velocitySquared = relativeVelocity.x * relativeVelocity.x + relativeVelocity.y * relativeVelocity.y;

        if(velocitySquared == 0.f){
            return 0.f;
        }

        const float cpaTime = -(relativePosition.x * relativeVelocity.x + relativePosition.y * relativeVelocity.y)/(velocitySquared);
        return cpaTime;
    }

    float predictAltitude(const Aircraft &ac, float time){
        const float altitudeChange = ac.vSpeed / 60.f * time;

        if(ac.targetAltitude > ac.altitude){
            return std::min(ac.altitude + altitudeChange, ac.targetAltitude);
        }

        if(ac.targetAltitude < ac.altitude){
            return std::max(ac.altitude - altitudeChange, ac.targetAltitude);
        }

        return ac.altitude;
    }

    bool getHorizontalConflictInterval(const Aircraft &a, const Aircraft &b, float &start, float &end){
        const sf::Vector2f relativePosition = a.position - b.position;
        const sf::Vector2f relativeVelocity = getHorizontalVelocity(a) - getHorizontalVelocity(b);

        const float velocitySquared = relativeVelocity.x * relativeVelocity.x + relativeVelocity.y * relativeVelocity.y;

        const float separationSquared = MIN_HORIZONTAL_SEPARATION * MIN_HORIZONTAL_SEPARATION;

        if(velocitySquared == 0.f){
            const float distanceSquared = relativePosition.x * relativePosition.x + relativePosition.y * relativePosition.y;

            start = 0.f;
            end = CONFLICT_PREDICTION_TIME;

            return distanceSquared < separationSquared;
        }

        const float cpaTime = calculateCPATime(a, b);

        const sf::Vector2f cpaPosition = relativePosition + relativeVelocity * cpaTime;

        const float cpaDistanceSquared = cpaPosition.x * cpaPosition.x + cpaPosition.y * cpaPosition.y;

        if(cpaDistanceSquared >= separationSquared){
            return false;
        }

        const float halfDuration = std::sqrt((separationSquared - cpaDistanceSquared) / velocitySquared);

        start = std::max(0.f, cpaTime - halfDuration);
        end = std::min(CONFLICT_PREDICTION_TIME, cpaTime + halfDuration);

        return start < end;

    }

    bool hasPredictedConflict(const Aircraft &a, const Aircraft &b){
        float start = 0.f;
        float end = 0.f;

        if(!getHorizontalConflictInterval(a, b, start, end)){
            return false;
        }
        
        std::array<float, 4> times = {
            start,
            end,
            std::clamp(getTimeToTarget(a), start, end),
            std::clamp(getTimeToTarget(b), start, end)
        };

        std::sort(times.begin(), times.end());

        for(std::size_t i = 0; i+1 < times.size(); ++i){
            if(times[i] == times[i + 1]){
                continue;
            }

            const float differenceStart = predictAltitude(a, times[i]) - predictAltitude(b, times[i]);
            const float differenceEnd = predictAltitude(a, times[i + 1]) - predictAltitude(b, times[i + 1]);

            const float min = std::min(differenceStart, differenceEnd);
            const float max = std::max(differenceStart, differenceEnd);

            if(min < MIN_VERTICAL_SEPARATION && max > -MIN_VERTICAL_SEPARATION){
                return true;
            }

        }
        
        return false;
    }
}

void updateConflicts(State &gs){
    for(Aircraft &ac : gs.aircrafts){
        ac.conflictLevel = ConflictLevel::None;
    }

    for(std::size_t i = 0; i < gs.aircrafts.size(); ++i){
        for(std::size_t j = i + 1; j < gs.aircrafts.size(); ++j){
            Aircraft &a = gs.aircrafts[i];
            Aircraft &b = gs.aircrafts[j];

            if(hasCurrentConflict(a,b)){
                a.conflictLevel = ConflictLevel::Active;
                b.conflictLevel = ConflictLevel::Active;
            }else if(hasPredictedConflict(a,b)){
                if(a.conflictLevel == ConflictLevel::None){
                    a.conflictLevel = ConflictLevel::Warning;
                }

                if(b.conflictLevel == ConflictLevel::None){
                    b.conflictLevel = ConflictLevel::Warning;
                }
            }
        }
    }
}