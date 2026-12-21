#include "State.hpp"

#include <iostream>

State::State(unsigned w, unsigned h, std::string title)
{
    window = sf::RenderWindow(sf::VideoMode({w, h}), title);
    view.setCenter({0.f, 0.f});
    view.setSize({static_cast<float>(w), static_cast<float>(h)});
    window.setView(view);

    if(!font.openFromFile("resources/fonts/DejaVuSansMono.ttf")){
        std::cerr << "Error loading font" << std::endl;
        window.close();
    }
    // aircrafts.push_back(
    //     {"AZA142", {-200.f, -150.f}, 120.f, 220.f, 8000.f}
    // );

    // aircrafts.push_back(
    //     {"BAW510", {200.f, -100.f}, 230.f, 260.f, 12000.f}
    // );

    // aircrafts.push_back(
    //     {"DLH840", {250.f, 180.f}, 300.f, 190.f, 6000.f}
    // );

    // aircrafts.push_back(
    //     {"RYR209", {-180.f, 200.f}, 45.f, 240.f, 10000.f}
    // );
    
}