////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include "Constants.hpp"
#include "State.hpp"
#include "Simulation.hpp"
#include "Events.hpp"
#include "Graphics.hpp"
#include "Traffic.hpp"
#include "Conflict.hpp"

#include <SFML/System/Clock.hpp>

// Main

int main()
{
    State gs(800, 600, "Vector ATC - Air Traffic Control Simulation");
    spawnTraffic(gs, INITIAL_AIRCRAFT_COUNT);
    gs.window.setFramerateLimit(60);
    gs.window.setKeyRepeatEnabled(false);

    sf::Clock clock;

    while (gs.window.isOpen()) // main loop
    {
        float deltaTime = clock.restart().asSeconds();
        // event loop and handler through callbacks
       handleEvents(gs);
        if(!gs.window.isOpen()){
            break;
        }

        updateSimulation(gs, deltaTime);
        updateTraffic(gs, deltaTime);
        updateConflicts(gs);
        // Show update
        doGraphics(gs);
    }

    return 0;
}