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

const float UNITS_PER_NM = 8.f; 
const float TIME_SCALE = 30.f; // Time simulation

///
////////////////////////////////////////////////////////////

// Aircraft struct
struct Aircraft {
    std::string callsign;
    sf::Vector2f position;
    float heading;
    float speed;
    float altitude;
};

////////////////////////////////////////////////////////////
/// GUI state

struct State
{
    sf::RenderWindow window;
    sf::View view;
    sf::Font font;
    std::vector<Aircraft> aircrafts;

    State(unsigned w, unsigned h, std::string title)
    {
        window = sf::RenderWindow(sf::VideoMode({w, h}), title);
        view.setCenter({0.f, 0.f});
        view.setSize({static_cast<float>(w), static_cast<float>(h)});
        window.setView(view);

        if(!font.openFromFile("resources/fonts/DejaVuSansMono.ttf")){
            std::cerr << "Error loading font" << std::endl;
            window.close();
        }
        aircrafts.push_back(
            {"AZA142", {-200.f, -150.f}, 120.f, 220.f, 8000.f}
        );

        aircrafts.push_back(
            {"BAW510", {200.f, -100.f}, 230.f, 260.f, 12000.f}
        );

        aircrafts.push_back(
            {"DLH840", {250.f, 180.f}, 300.f, 190.f, 6000.f}
        );

        aircrafts.push_back(
            {"RYR209", {-180.f, 200.f}, 45.f, 240.f, 10000.f}
        );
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
    if(resized.size.x == 0 || resized.size.y == 0){
        return;
    }
    gs.view.setSize(sf::Vector2f(resized.size));
    gs.window.setView(gs.view);
}

template <typename T>
void handle(const T &, State &gs)
{
    // All unhandled events will end up here
}

void updateAircraft(Aircraft &aircraft, float deltaTime)
{
    const float radians = sf::degrees(aircraft.heading).asRadians();

    const float speedPerSeconds = aircraft.speed / 3600.f * UNITS_PER_NM; // Speed in units per second from knots

    sf::Vector2f velocity = {
        std::sin(radians) * speedPerSeconds,
        -std::cos(radians) * speedPerSeconds
    };

    aircraft.position = aircraft.position + velocity * deltaTime * TIME_SCALE;
}

void updateSimulation(State &gs, float deltaTime){
    for(Aircraft &ac : gs.aircrafts){
        updateAircraft(ac, deltaTime);
    }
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
    const sf::Vector2f size = gs.view.getSize();
    const float halfWidth = size.x / 2.f;
    const float halfHeight = size.y / 2.f;

    const float spacing = 80.f;

    const float startX = std::ceil(-halfWidth / spacing) * spacing;
    const float startY = std::ceil(-halfHeight / spacing) * spacing;
    sf::VertexArray grid(sf::PrimitiveType::Lines);

    for (float x = startX; x <= halfWidth; x += spacing) {
        grid.append(sf::Vertex{{x, -halfHeight}, RADAR_GRID});
        grid.append(sf::Vertex{{x, halfHeight}, RADAR_GRID});
    }

    for (float y = startY; y <= halfHeight; y += spacing) {
        grid.append(sf::Vertex{{-halfWidth, y}, RADAR_GRID});
        grid.append(sf::Vertex{{halfWidth, y}, RADAR_GRID});
    }

    gs.window.draw(grid);
}

void drawRangeRings(State &gs) {
    const sf::Vector2f center = {0.f, 0.f};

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
        0.f, 0.f});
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

void drawAircraft(State &gs, const Aircraft &aircraft){
    sf::ConvexShape symbol(3);

    symbol.setPoint(0, {12.f, 0.f});
    symbol.setPoint(1, {-8.f, -9.f});
    symbol.setPoint(2, {-8.f, 9.f});

    symbol.setFillColor(RADAR_PRIMARY);

    symbol.setPosition(aircraft.position);
    symbol.setRotation(sf::degrees(aircraft.heading - 90.f));

    gs.window.draw(symbol);
}

void drawAircraftLabel(State &gs, const Aircraft &aircraft) {
    sf::Text label(gs.font);
    label.setCharacterSize(12);
    label.setFillColor(RADAR_PRIMARY);

    std::string info = aircraft.callsign + "\n" +
        std::to_string(static_cast<int>(aircraft.altitude)) + " FT\n" +
        std::to_string(static_cast<int>(aircraft.speed)) + " KT";

    label.setString(info);

    label.setPosition(aircraft.position + sf::Vector2f(18.f, -20.f));
    gs.window.draw(label);
}

void doGraphics(State &gs)
{
    gs.window.clear(RADAR_BACKGROUND);

    drawGrid(gs);
    drawRangeRings(gs);
    drawRunway(gs);

    for(const Aircraft &ac : gs.aircrafts){
        drawAircraft(gs, ac);
        drawAircraftLabel(gs, ac);
    }

    doGUI(gs);

    gs.window.display();
}
///
////////////////////////////////////////////////////////////

int main()
{
    State gs(800, 600, "Vector ATC - Air Traffic Control Simulation");
    gs.window.setFramerateLimit(60);

    sf::Clock clock;

    while (gs.window.isOpen()) // main loop
    {
        float deltaTime = clock.restart().asSeconds();
        // event loop and handler through callbacks
        gs.window.handleEvents([&](const auto &event)
                               { handle(event, gs); });

        if(!gs.window.isOpen()){
            break;
        }

        updateSimulation(gs, deltaTime);
        // Show update
        doGraphics(gs);
    }

    return 0;
}