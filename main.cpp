////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <SFML/Graphics.hpp>

#include <vector>
#include <string>
#include <iostream>
#include <cstdint>
#include <cmath>
#include <optional>
#include <algorithm>
#include <cstddef>
#include <deque>

////////////////////////////////////////////////////////////
/// Utility

template <typename T1, typename T2>
double dist(sf::Vector2<T1> p1, sf::Vector2<T2> p2)
{
    return sqrt((p1.x - p2.x) * (p1.x - p2.x) + (p1.y - p2.y) * (p1.y - p2.y));
}

// Colors
const sf::Color GRAY(128, 128, 128, 255);
const sf::Color RADAR_BACKGROUND(8, 20, 16);
const sf::Color RADAR_GRID(27, 52, 42);
const sf::Color RADAR_PRIMARY(101, 234, 164);
const sf::Color RADAR_WARNING(255, 192, 105);
const sf::Color RADAR_CONFLICT(255,  85, 85);

//Settings
const float HISTORY_INTERVAL = 15.f;
const std::size_t MAX_HISTORY_POINTS = 6;
const float PREDICTION_MINUTES = 3.f;

const float UNITS_PER_NM = 8.f; 
const float TIME_SCALE = 10.f; // Time simulation

// Zoom
const float MIN_ZOOM = 0.5f;
const float MAX_ZOOM = 5.f;
const float ZOOM_STEP = 1.1f;

// Altitude limits
const float MIN_ALTITUDE = 0.f;
const float MAX_ALTITUDE = 30000.f;

// GUI panel height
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

    float targetAltitude = altitude;
    float vSpeed = 1500.f; // Vertical speed in feet per minute

    std::deque<sf::Vector2f> history;
    float historyElapsed = 0.f;
};

// Utilities
std::string getVerticalStatus(const Aircraft &ac){
    if(ac.altitude < ac.targetAltitude){
        return "CLB";
    }
    if(ac.altitude > ac.targetAltitude){
        return "DES";
    }
    return "LVL";
}

////////////////////////////////////////////////////////////
/// GUI state

struct State
{
    sf::RenderWindow window;
    sf::View view;
    sf::Font font;
    std::vector<Aircraft> aircrafts;
    std::optional<std::size_t> selectedAircraft;
    bool showHistory = true;
    bool showPrediction = true;
    bool showVerticalProfile = false;
    bool paused = false;
    float zoomLevel = 1.f;

    bool isPanning = false;
    sf::Vector2i lastMousePosition{0, 0};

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
    std::string statusInfo = gs.paused ? "PAUSED" : "RUNNING";

    statusInfo += " | ZOOM: " + std::to_string(static_cast<int>(gs.zoomLevel * 100.f)) + "%";

    status.setString(statusInfo);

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
    controls.setString("Arrows: HDG/SPD | W/S: ALT | V: View vertical | SPACE: Pause/Resume | Scroll: Zoom | RMB: Pan | R: Reset View | H: Show/Hide Trail | P: Show/Hide Heading | ESC: Exit");
    controls.setPosition({12.f, size.y - panelHeight + 52.f});

    gs.window.draw(controls);

    gs.window.setView(gs.view);
}

void drawGrid(State &gs) {
    const sf::Vector2f size = gs.view.getSize();
    const sf::Vector2f center = gs.view.getCenter();
    
    const float left = center.x - size.x / 2.f;
    const float right = center.x + size.x / 2.f;
    const float top = center.y - size.y / 2.f;
    const float bottom = center.y + size.y / 2.f;

    const float spacing = 80.f;

    const float startX = std::ceil(left / spacing) * spacing;
    const float startY = std::ceil(top / spacing) * spacing;
    sf::VertexArray grid(sf::PrimitiveType::Lines);

    for (float x = startX; x <= right; x += spacing) {
        grid.append(sf::Vertex{{x, bottom}, RADAR_GRID});
        grid.append(sf::Vertex{{x, top}, RADAR_GRID});
    }

    for (float y = startY; y <= bottom; y += spacing) {
        grid.append(sf::Vertex{{left, y}, RADAR_GRID});
        grid.append(sf::Vertex{{right, y}, RADAR_GRID});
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
        std::to_string(static_cast<int>(aircraft.altitude)) + " FT " + getVerticalStatus(aircraft) + "\n" +
        std::to_string(static_cast<int>(aircraft.speed)) + " KT";

    label.setString(info);

    label.setPosition(aircraft.position + sf::Vector2f(18.f, -20.f));
    gs.window.draw(label);
}

void drawAircraftHistory(State &gs, const Aircraft &ac){
    const std::size_t count = ac.history.size();
    const float radius = 2.f;

    if(count == 0){
        return;
    }

    for(std::size_t i = 0; i < count; ++i){
        sf::CircleShape point(radius, 12);
        point.setOrigin({radius, radius});
        point.setPosition(ac.history[i]);

        const float opacity = static_cast<float>(i + 1) / static_cast<float>(count);
        sf::Color color = RADAR_PRIMARY;
        color.a = static_cast<std::uint8_t>(opacity * 200.f);

        point.setFillColor(color);

        gs.window.draw(point);

    }
}

void drawAircraftPrediction(State &gs, const Aircraft &ac){
    const sf::Vector2f velocity = getHorizontalVelocity(ac);

    const float duration = PREDICTION_MINUTES * 60.f;

    sf::VertexArray prediction(sf::PrimitiveType::Lines);

    const sf::Color color(101, 234, 164, 170);

    for(float t = 0.f; t < duration; t+=10.f){
        const sf::Vector2f start = ac.position + velocity * t;

        const sf::Vector2f end = ac.position + velocity * std::min(t + 5.f, duration);

        prediction.append(sf::Vertex{start, color});
        prediction.append(sf::Vertex{end, color});
    }

    const float length = std::sqrt(velocity.x * velocity.x + velocity.y * velocity.y);

    const sf::Vector2f perpendicular = {-velocity.y / length, velocity.x / length};

    const float tickSize = 4.f;

    for(float t = 60.f; t<=duration; t += 60.f ){
        const sf::Vector2f center = ac.position + velocity * t;
        const sf::Vector2f start = center - perpendicular * tickSize;
        const sf::Vector2f end = center + perpendicular * tickSize;

        prediction.append(sf::Vertex{start, color});
        prediction.append(sf::Vertex{end, color});
    }

    gs.window.draw(prediction);
}

void drawVerticalProfile(State &gs){
    const sf::Vector2f size(gs.window.getSize());

    if(size.x < 320.f || size.y < 240.f){
        return;
    }

    sf::View profileView(sf::FloatRect({0.f, 0.f}, size));
    gs.window.setView(profileView);

    sf::Text title(gs.font);
    title.setCharacterSize(18);
    title.setFillColor(RADAR_PRIMARY);
    title.setString("VERTICAL PROFILE DISPLAY");
    title.setPosition({15.f, 12.f});

    gs.window.draw(title);

    if(!gs.selectedAircraft.has_value() || gs.selectedAircraft.value() >= gs.aircrafts.size()){
        title.setCharacterSize(13);
        title.setPosition({15.f, 45.f});
        title.setString("Selected an aircraft in radar view.");

        gs.window.draw(title);
        gs.window.setView(gs.view);
        return;
    }

    const Aircraft &ac = gs.aircrafts[gs.selectedAircraft.value()];

    //Draw vertical profile for selected AC
    const float left = 75.f;
    const float right = size.x - 25.f;
    const float top = 85.f;
    const float bottom = size.y - GUI_PANEL_HEIGHT - 35.f;

    const float width = right - left;
    const float height = bottom - top;

    const float minutesToTarget = std::abs(ac.targetAltitude - ac.altitude) / (ac.vSpeed);

    const float maxMinutes = std::max(20.f, std::ceil(minutesToTarget / 5.f) * 5.f);

    sf::Text details(gs.font);
    details.setCharacterSize(13);
    details.setFillColor(RADAR_PRIMARY);
    details.setPosition({15.f, 42.f});

    const int totalSeconds = static_cast<int>(std::ceil(minutesToTarget * 60.f));
    const int min = totalSeconds / 60;
    const int sec = totalSeconds % 60;

    details.setString(
        ac.callsign + " | " +
        getVerticalStatus(ac) + " | " +
        " CURRENT: " + std::to_string(static_cast<int>(ac.altitude)) + " FT | TARGET: " +
        std::to_string(static_cast<int>(ac.targetAltitude)) + " FT | " + "TIME TO TARGET: " +
        std::to_string(static_cast<int>(min)) + "min " + std::to_string(static_cast<int>(sec)) + "s" 
    );

    gs.window.draw(details);

    // Draw axes and grid
    sf::VertexArray profileGrid(sf::PrimitiveType::Lines);

    for(float alt = 0.f; alt <= MAX_ALTITUDE; alt += 5000.f){
        float y = bottom - alt / MAX_ALTITUDE * height;

        profileGrid.append(sf::Vertex{{left, y}, RADAR_GRID});
        profileGrid.append(sf::Vertex{{right, y}, RADAR_GRID});

        sf::Text altitudeLabel(gs.font);
        altitudeLabel.setCharacterSize(11);
        altitudeLabel.setFillColor(RADAR_PRIMARY);

        altitudeLabel.setString(std::to_string(static_cast<int>(alt)));
        altitudeLabel.setPosition({15.f, y - 7.f});
        gs.window.draw(altitudeLabel);
    }

    for(float minutes = 0.f; minutes <= maxMinutes; minutes+=5.f){
        float x = left + minutes / maxMinutes * width;

        profileGrid.append(sf::Vertex{{x, top}, RADAR_GRID});
        profileGrid.append(sf::Vertex{{x, bottom}, RADAR_GRID});

        sf::Text timeLabel(gs.font);
        timeLabel.setCharacterSize(11);
        timeLabel.setFillColor(RADAR_PRIMARY);

        timeLabel.setString(
            std::to_string(static_cast<int>(minutes)));

        timeLabel.setPosition({x - 10.f, bottom + 8.f});

        gs.window.draw(timeLabel);
    }

    gs.window.draw(profileGrid);

    sf::Vector2f currentPoint = {
        left,
        bottom - ac.altitude / MAX_ALTITUDE * height
    };

    sf::Vector2f targetPoint = {
        left + minutesToTarget / maxMinutes * width,
        bottom - ac.targetAltitude / MAX_ALTITUDE * height
    };

    sf::Vector2f finalPoint = {
        right,
        targetPoint.y
    };

    sf::VertexArray profile(sf::PrimitiveType::LineStrip);

    profile.append(sf::Vertex{currentPoint, RADAR_PRIMARY});
    profile.append(sf::Vertex{targetPoint, RADAR_PRIMARY});
    profile.append({sf::Vertex{finalPoint, RADAR_PRIMARY}});

    sf::VertexArray targetLine(sf::PrimitiveType::Lines);

    targetLine.append(sf::Vertex{{left, targetPoint.y}, RADAR_WARNING});
    targetLine.append(sf::Vertex{{right, targetPoint.y}, RADAR_WARNING});

    gs.window.draw(targetLine);
    
    gs.window.draw(profile);
    gs.window.setView(gs.view);

}

void doGraphics(State &gs)
{
    gs.window.clear(RADAR_BACKGROUND);

    if(gs.showVerticalProfile)
    {
    drawVerticalProfile(gs);
    }else {
        drawGrid(gs);
        drawRangeRings(gs);
        drawRunway(gs);
        for(std::size_t i = 0; i < gs.aircrafts.size(); ++i){
            const Aircraft &ac = gs.aircrafts[i];
            bool selected = gs.selectedAircraft.has_value() && gs.selectedAircraft.value() == i;

            if(gs.showHistory){
                drawAircraftHistory(gs, ac);
            }
            if(gs.showPrediction){
                drawAircraftPrediction(gs, ac);
            }

            drawAircraft(gs, ac, selected);
            drawAircraftLabel(gs, ac);

            
        }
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