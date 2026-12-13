////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <SFML/Graphics.hpp>

#include <vector>
#include <string>
#include <iostream>
#include <math.h>
#include <cmath>

////////////////////////////////////////////////////////////
/// Utility

template <typename T1, typename T2>
double dist(sf::Vector2<T1> p1, sf::Vector2<T2> p2)
{
    return sqrt((p1.x - p2.x) * (p1.x - p2.x) + (p1.y - p2.y) * (p1.y - p2.y));
}

const sf::Color GRAY(128, 128, 128, 255);
const sf::Color RADAR_BACKGROUND(8, 20, 16);
const sf::Color RADAR_GRID(27, 52, 42);
const sf::Color RADAR_PRIMARY(101, 234, 164);
const sf::Color RADAR_WARNING(255, 192, 105);
const sf::Color RADAR_CONFLICT(255,  85, 85);

///
////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////
/// GUI state

struct State
{
    sf::RenderWindow window;

    State(unsigned w, unsigned h, std::string title)
    {
        window = sf::RenderWindow(sf::VideoMode({w, h}), title);
    }
};

///
////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////
/// Callback functions
void handle(const sf::Event::Closed &, State &gs)
{
    gs.window.close();
}

void handle(const sf::Event::TextEntered &textEnter, State &gs)
{
}

void handle(const sf::Event::KeyPressed &keyPressed, State &gs)
{
    if(keyPressed.code == sf::Keyboard::Key::Escape){
        gs.window.close();
    }
}

void handle(const sf::Event::MouseMoved &mouseMoved, State &gs)
{
}

void handle(const sf::Event::MouseButtonPressed &mouseBP, State &gs)
{
}

void handle(const sf::Event::MouseButtonReleased &, State &gs)
{
}

void handle(const sf::Event::Resized &resized, State &gs)
{
    sf::FloatRect visibleArea({0.f, 0.f}, sf::Vector2f(resized.size));
    gs.window.setView(sf::View(visibleArea));
}

template <typename T>
void handle(const T &, State &gs)
{
    // All unhandled events will end up here
}
///
////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////
/// Graphics
void doGUI(State &gs)
{
    // TODO: here code to display the menus
}

void drawGrid(State &gs) {
    const sf::Vector2f size(gs.window.getSize());
    const float width = size.x;
    const float height = size.y;

    const float spacing = 80.f;

    const sf::Vector2f center = size / 2.f;

    const float offsetX = std::fmod(center.x, spacing);
    const float offsetY = std::fmod(center.y, spacing);

    sf::VertexArray grid(sf::PrimitiveType::Lines);

    for (float x = offsetX; x <= width; x += spacing) {
        grid.append(sf::Vertex{{x, 0.f}, RADAR_GRID});
        grid.append(sf::Vertex{{x, height}, RADAR_GRID});
    }

    for (float y = offsetY; y <= height; y += spacing) {
        grid.append(sf::Vertex{{0.f, y}, RADAR_GRID});
        grid.append(sf::Vertex{{width, y}, RADAR_GRID});
    }

    gs.window.draw(grid);
}

void drawRangeRings(State &gs) {
    const sf::Vector2f size(gs.window.getSize());
    const sf::Vector2f center = size / 2.f;

    const float spacing = 80.f;

    for(int i = 1; i <= 4; ++i) {
        float radius = spacing * i;
        sf::CircleShape ring(radius, 180);

        ring.setOrigin({radius, radius});
        ring.setPosition(center);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineColor(sf::Color(56, 96, 75));
        ring.setOutlineThickness(1.f);
        gs.window.draw(ring);
    }
}

void drawRunway(State &gs){
    sf::RectangleShape runway(sf::Vector2f(130.f, 16.f));
    runway.setOrigin(runway.getSize() / 2.f);
    runway.setPosition({
        gs.window.getSize().x / 2.f,
        gs.window.getSize().y / 2.f});
    runway.setFillColor(sf::Color(56, 96, 75));
    runway.setRotation(sf::degrees(-35.f));
    gs.window.draw(runway);

    // Draw runway markings
    const float dashLength = 7.f;
    const float dashHeight = 2.f;
    const float gap = 5.f;
    const float margin = 5.f;

    for(float x = margin; x + dashLength <= runway.getSize().x - margin; x += dashLength + gap) {
        sf::RectangleShape dash({dashLength, dashHeight});

        dash.setFillColor(sf::Color::White);
        dash.setOrigin({0.f, dashHeight / 2.f});

        sf::Vector2f localPosition = {
            x, 
            runway.getSize().y / 2.f
        };

        dash.setPosition(runway.getTransform().transformPoint(localPosition));

        dash.setRotation(runway.getRotation());

        gs.window.draw(dash);
    }
}

void doGraphics(State &gs)
{
    gs.window.clear(RADAR_BACKGROUND);

    drawGrid(gs);
    drawRangeRings(gs);
    drawRunway(gs);

    doGUI(gs);

    gs.window.display();
}
///
////////////////////////////////////////////////////////////

int main()
{
    State gs(800, 600, "Vector ATC - Air Traffic Control Simulation");
    gs.window.setFramerateLimit(60);

    while (gs.window.isOpen()) // main loop
    {
        // event loop and handler through callbacks
        gs.window.handleEvents([&](const auto &event)
                               { handle(event, gs); });

        if(!gs.window.isOpen()){
            break;
        }

        // Show update
        doGraphics(gs);
    }

    return 0;
}