////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <SFML/Graphics.hpp>

#include <vector>
#include <string>
#include <iostream>
#include <math.h>
#include <cmath>
#include <optional>
#include <algorithm>
#include <cstddef>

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

const float GUI_PANEL_HEIGHT = 75.f;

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
    std::optional<std::size_t> selectedAircraft;
    bool paused = false;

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
    using Key = sf::Keyboard::Key;

    if(keyPressed.code == sf::Keyboard::Key::Escape){
        gs.window.close();
        return;
    }

    if(keyPressed.code == Key::Space){
        gs.paused = !gs.paused;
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
        default:
            break;
    }
    ac.heading = std::fmod(ac.heading + 360.f, 360.f);
}

void handle(const sf::Event::MouseMoved &mouseMoved, State &gs)
{
}

void handle(const sf::Event::MouseButtonPressed &mouseBP, State &gs)
{
    if(mouseBP.button != sf::Mouse::Button::Left)
        return;
    
    if(mouseBP.position.y >= static_cast<float>(gs.window.getSize().y) - GUI_PANEL_HEIGHT){
        return;
    }
    
    const sf::Vector2f mousePosition = gs.window.mapPixelToCoords({mouseBP.position.x, mouseBP.position.y});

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
    if(gs.paused){
        return;
    }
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
    const sf::Vector2f size(gs.window.getSize());
    const float panelHeight = GUI_PANEL_HEIGHT;

    sf::View guiView(
        sf::FloatRect({0.f, 0.f}, size)
    );

    gs.window.setView(guiView);
    sf::RectangleShape panel({size.x, panelHeight});

    panel.setPosition({0.f, size.y - panelHeight});

    panel.setFillColor(sf::Color(20, 38, 30));

    gs.window.draw(panel);

    sf::Text status(gs.font);
    status.setCharacterSize(13);
    status.setString(gs.paused ? "PAUSED" : "RUNNING");
    status.setFillColor(gs.paused ? RADAR_WARNING : RADAR_PRIMARY);
    status.setPosition({12.f, size.y - panelHeight + 8.f});
    gs.window.draw(status);

    sf::Text selectedAircraftInfo(gs.font);
    selectedAircraftInfo.setCharacterSize(13);
    selectedAircraftInfo.setFillColor(RADAR_PRIMARY);
    selectedAircraftInfo.setPosition({12.f, size.y - panelHeight + 30.f});
    if(gs.selectedAircraft.has_value() && gs.selectedAircraft.value() < gs.aircrafts.size()){
        const Aircraft &ac = gs.aircrafts[gs.selectedAircraft.value()];
        std::string info = ac.callsign + " | ALT: " + std::to_string(static_cast<int>(ac.altitude)) + " FT | SPD: " + std::to_string(static_cast<int>(ac.speed)) + " KT | HDG: " + std::to_string(static_cast<int>(ac.heading)) + " DEG";
        selectedAircraftInfo.setString(info);
    } else {
        selectedAircraftInfo.setString("NO AIRCRAFT SELECTED");
    }
    gs.window.draw(selectedAircraftInfo);

    sf::Text controls(gs.font);

    controls.setCharacterSize(11);
    controls.setFillColor(sf::Color(137, 173, 152));
    controls.setString("L/R Arrow: Change Heading | U/D Arrow: Change Speed | SPACE: Pause/Resume | ESC: Exit");
    controls.setPosition({12.f, size.y - panelHeight + 52.f});

    gs.window.draw(controls);

    gs.window.setView(gs.view);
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

void drawAircraft(State &gs, const Aircraft &aircraft, bool selected){
    sf::ConvexShape symbol(3);

    symbol.setPoint(0, {12.f, 0.f});
    symbol.setPoint(1, {-8.f, -9.f});
    symbol.setPoint(2, {-8.f, 9.f});

    symbol.setFillColor(selected ? sf::Color::White : RADAR_PRIMARY);

    symbol.setPosition(aircraft.position);
    symbol.setRotation(sf::degrees(aircraft.heading - 90.f));

    gs.window.draw(symbol);

    if(selected){
        sf::CircleShape selectionRing(15.f, 60);

        selectionRing.setOrigin({15.f, 15.f});
        selectionRing.setPosition(aircraft.position);
        selectionRing.setFillColor(sf::Color::Transparent);
        selectionRing.setOutlineColor(sf::Color::White);
        selectionRing.setOutlineThickness(1.f);
        gs.window.draw(selectionRing);
    }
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

    for(std::size_t i = 0; i < gs.aircrafts.size(); ++i){
        const Aircraft &ac = gs.aircrafts[i];
        bool selected = gs.selectedAircraft.has_value() && gs.selectedAircraft.value() == i;

        drawAircraft(gs, ac, selected);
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
    gs.window.setKeyRepeatEnabled(false);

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