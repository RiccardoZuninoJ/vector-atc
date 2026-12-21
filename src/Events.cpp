#include "Events.hpp"
#include "Constants.hpp"

#include <SFML/Window/Event.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace {
    template <typename T1, typename T2>
    double dist(sf::Vector2<T1> p1, sf::Vector2<T2> p2)
    {
        return std::sqrt((p1.x - p2.x) * (p1.x - p2.x) + (p1.y - p2.y) * (p1.y - p2.y));
    }
    void handle(const sf::Event::Closed &, State &gs)
    {
        gs.window.close();
    }

    void handle(const sf::Event::KeyPressed &keyPressed, State &gs)
    {
        using Key = sf::Keyboard::Key;

        // Global commands
        if(keyPressed.code == sf::Keyboard::Key::Escape){
            gs.window.close();
            return;
        }

        if(keyPressed.code == Key::H){
            gs.showHistory = !gs.showHistory;
            return;
        }

        if(keyPressed.code == Key::P){
            gs.showPrediction = !gs.showPrediction;
            return;
        }

        if(keyPressed.code == Key::Space){
            gs.paused = !gs.paused;
            return;
        }

        if(keyPressed.code == Key::V){
            gs.showVerticalProfile = !gs.showVerticalProfile;
            gs.isPanning = false;
            return;
        }

        if(keyPressed.code == Key::R){
            gs.zoomLevel = 1.f;
            gs.isPanning = false;
            gs.view.setCenter({0.f, 0.f});
            gs.view.setSize(
                sf::Vector2f(gs.window.getSize())
            );

            gs.window.setView(gs.view);

            return;
        }

        if(keyPressed.code == Key::N){
            if(!gs.paused){
                spawnIncomingAircraft(gs);
            }

            return;
        }

        if(!gs.selectedAircraft.has_value()){
            return;
        }

        if(gs.selectedAircraft.value() >= gs.aircrafts.size()){
            return;
        }

        Aircraft &ac = gs.aircrafts[gs.selectedAircraft.value()];

        switch (keyPressed.code){
            case Key::Left:
                ac.heading -= 5.f;
                break;
            case Key::Right:
                ac.heading += 5.f;
                break;
            case Key::Up:
                ac.speed = std::clamp(ac.speed + 5.f, 100.f, 400.f);            
                break;
            case Key::Down:
                ac.speed = std::clamp(ac.speed - 5.f, 100.f, 400.f);
                break;
            case Key::W:
                ac.targetAltitude = std::clamp(ac.targetAltitude + 1000.f, MIN_ALTITUDE, MAX_ALTITUDE);
                break;
            case Key::S:
                ac.targetAltitude = std::clamp(ac.targetAltitude - 1000.f, MIN_ALTITUDE, MAX_ALTITUDE);
                break;
            default:
                break;
        }
        ac.heading = std::fmod(ac.heading + 360.f, 360.f);
    }

    void handle(const sf::Event::MouseMoved &mouseMoved, State &gs){
        if(!gs.isPanning || gs.showVerticalProfile){
            return;
        }

        const sf::Vector2f previous = gs.window.mapPixelToCoords(gs.lastMousePosition, gs.view);

        const sf::Vector2f current = gs.window.mapPixelToCoords(mouseMoved.position, gs.view);

        gs.view.move(previous - current);

        gs.lastMousePosition = mouseMoved.position;

        gs.window.setView(gs.view);
    }

    void handle(const sf::Event::MouseButtonPressed &mouseBP, State &gs)
    {
        if(gs.showVerticalProfile)
            return;

        if(mouseBP.position.y >= static_cast<float>(gs.window.getSize().y) - GUI_PANEL_HEIGHT){
            return;
        }

        if(mouseBP.button == sf::Mouse::Button::Right){
            gs.isPanning = true;
            gs.lastMousePosition = {mouseBP.position.x, mouseBP.position.y};
            return;
        }

        if(mouseBP.button != sf::Mouse::Button::Left)
            return;

        const sf::Vector2f mousePosition = gs.window.mapPixelToCoords(mouseBP.position, gs.view);

        const double selectionRadius = 15.0;
        double closestDistance = selectionRadius;

        gs.selectedAircraft.reset();

        for(std::size_t i = 0; i < gs.aircrafts.size(); ++i){
            double distance = dist(mousePosition, gs.aircrafts[i].position);
            if(distance < closestDistance){
                closestDistance = distance;
                gs.selectedAircraft = i;
            }
        }
    }

    void handle(const sf::Event::MouseWheelScrolled &wheel, State &gs){
        if(gs.showVerticalProfile)
            return;
        
        if(wheel.wheel != sf::Mouse::Wheel::Vertical){
            return;
        }

        if(wheel.position.y >= static_cast<float>(gs.window.getSize().y) - GUI_PANEL_HEIGHT){
            return;
        }

        const float oldZoom = gs.zoomLevel;

        gs.zoomLevel = std::clamp(gs.zoomLevel * std::pow(ZOOM_STEP, wheel.delta), MIN_ZOOM, MAX_ZOOM);

        const sf::Vector2f before = gs.window.mapPixelToCoords(wheel.position, gs.view);

        gs.view.zoom(oldZoom / gs.zoomLevel);

        const sf::Vector2f after = gs.window.mapPixelToCoords(wheel.position, gs.view);

        gs.view.move(before - after);

        gs.window.setView(gs.view);
    }

    void handle(const sf::Event::MouseButtonReleased &mouseBR, State &gs)
    {
        if(mouseBR.button == sf::Mouse::Button::Right){
            gs.isPanning = false;
        }
    }

    void handle(const sf::Event::Resized &resized, State &gs)
    {
        if(resized.size.x == 0 || resized.size.y == 0){
            return;
        }
        gs.view.setSize(sf::Vector2f(resized.size) / gs.zoomLevel);

        gs.isPanning = false;

        gs.window.setView(gs.view);
    }

    void handle(const sf::Event::FocusLost &, State &gs)
    {
        gs.isPanning = false;
    }

    template <typename T>
    void handle(const T &, State &gs)
    {
        // All unhandled events will end up here
    }
}

void handleEvents(State &gs){
    gs.window.handleEvents([&](const auto &event){
        handle(event, gs);
    });
}