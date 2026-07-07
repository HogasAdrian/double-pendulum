#include <SFML/Graphics.hpp>
#include <cmath>
#include <iostream>
#include <sstream>

// ---------------- Utility ----------------
float clamp(float v, float lo, float hi)
{
    return std::max(lo, std::min(v, hi));
}

float radToDeg(float rad)
{
    return rad * 180.f / 3.14159265f;
}

// ---------------- Main ----------------
int main()
{
    constexpr float PI = 3.14159265f;
    constexpr float g = 9.81f;
    constexpr std::size_t MAX_TRAIL_POINTS = 2500;

    // Conversion constant: pixels per meter (for display vs simulation)
    constexpr float PIXELS_PER_METER = 100.f; // 100 pixels = 1 meter

    // Pendulum parameters (initial lengths in meters, masses in kg)
    float L1_m = 2.f; // meters
    float L2_m = 2.f; // meters

    float m1 = 40.f;  // kg
    float m2 = 40.f;  // kg

    // Convert to pixels for simulation
    auto lengthToPixels = [&](float meters) { return meters * PIXELS_PER_METER; };
    auto pixelsToLength = [&](float pixels) { return pixels / PIXELS_PER_METER; };

    float L1 = lengthToPixels(L1_m);
    float L2 = lengthToPixels(L2_m);

    const float minLen_m = 0.5f;  // 0.5 meters
    const float maxLen_m = 4.0f;  // 4 meters

    const float minMass = 0.1f, maxMass = 100.f;

    // State
    float a1 = PI / 2.f, a2 = PI / 2.f;
    float a1_v = 0.f, a2_v = 0.f;

    float speed = 3.f;
    const float minSpeed = 1.f, maxSpeed = 10.f;
    const float damping = 0.998f;

    // Window
    sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
    sf::RenderWindow window(desktop, "Double Pendulum", sf::Style::Fullscreen);
    window.setVerticalSyncEnabled(true);

    sf::Vector2f origin(desktop.width / 2.f, 200.f);

    // Trail
    sf::VertexArray trail(sf::LineStrip);

    // ---------------- Font ----------------
    sf::Font font;
    if (!font.loadFromFile("D:/visual studio/source/repos/double pendul/double pendul/Arialfolder/ARIAL.TTF"))
    {
        std::cout << "Font not found!\n";
        return 0;
    }

    // ---------------- Sliders ----------------
    const float sliderWidth = 300.f;
    const float sliderHeight = 6.f;

    auto makeSlider = [&](float y)
        {
            sf::RectangleShape s({ sliderWidth, sliderHeight });
            s.setPosition(220.f, y);
            s.setFillColor(sf::Color(120, 120, 120));
            return s;
        };

    auto makeKnob = [&]()
        {
            sf::CircleShape k(10.f);
            k.setOrigin(10.f, 10.f);
            k.setFillColor(sf::Color::White);
            return k;
        };

    sf::RectangleShape sliderL1 = makeSlider(desktop.height - 280.f);
    sf::RectangleShape sliderL2 = makeSlider(desktop.height - 220.f);
    sf::RectangleShape sliderM1 = makeSlider(desktop.height - 160.f);
    sf::RectangleShape sliderM2 = makeSlider(desktop.height - 100.f);
    sf::RectangleShape sliderSpeed = makeSlider(desktop.height - 40.f);

    sf::CircleShape knobL1 = makeKnob();
    sf::CircleShape knobL2 = makeKnob();
    sf::CircleShape knobM1 = makeKnob();
    sf::CircleShape knobM2 = makeKnob();
    sf::CircleShape knobSpeed = makeKnob();

    // ---------------- Labels + Value Text ----------------
    auto makeText = [&](float x, float y)
        {
            sf::Text t("", font, 24);
            t.setPosition(x, y);
            t.setFillColor(sf::Color::White);
            return t;
        };

    sf::Text textL1 = makeText(20.f, desktop.height - 300.f);
    sf::Text textL2 = makeText(20.f, desktop.height - 240.f);
    sf::Text textM1 = makeText(20.f, desktop.height - 180.f);
    sf::Text textM2 = makeText(20.f, desktop.height - 120.f);
    sf::Text textSpeed = makeText(20.f, desktop.height - 60.f);

    sf::Text angleDisplay = makeText(desktop.width - 400.f, 30.f);

    // ---------------- Drag Flags ----------------
    bool dragL1 = false, dragL2 = false, dragM1 = false;
    bool dragM2 = false, dragSpeed = false;
    bool dragBob1 = false, dragBob2 = false;

    sf::Clock clock;

    // ---------------- Main Loop ----------------
    while (window.isOpen())
    {
        sf::Event event;
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed ||
                (event.type == sf::Event::KeyPressed &&
                    event.key.code == sf::Keyboard::Escape))
            {
                window.close();
            }

            // ---------------- Mouse Press ----------------
            if (event.type == sf::Event::MouseButtonPressed)
            {
                sf::Vector2f m(event.mouseButton.x, event.mouseButton.y);

                dragL1 = knobL1.getGlobalBounds().contains(m);
                dragL2 = knobL2.getGlobalBounds().contains(m);
                dragM1 = knobM1.getGlobalBounds().contains(m);
                dragM2 = knobM2.getGlobalBounds().contains(m);
                dragSpeed = knobSpeed.getGlobalBounds().contains(m);

                // Bob positions
                sf::Vector2f p1(origin.x + L1 * sin(a1), origin.y + L1 * cos(a1));
                sf::Vector2f p2(p1.x + L2 * sin(a2), p1.y + L2 * cos(a2));

                if (!dragL1 && !dragL2 && !dragM1 && !dragM2 && !dragSpeed)
                {
                    if (std::hypot(m.x - p1.x, m.y - p1.y) < std::sqrt(m1))
                    {
                        dragBob1 = true;
                        a1_v = a2_v = 0;
                        trail.clear();
                    }
                    else if (std::hypot(m.x - p2.x, m.y - p2.y) < std::sqrt(m2))
                    {
                        dragBob2 = true;
                        a1_v = a2_v = 0;
                        trail.clear();
                    }
                }
            }

            // ---------------- Mouse Release ----------------
            if (event.type == sf::Event::MouseButtonReleased)
            {
                dragL1 = dragL2 = dragM1 = dragM2 = dragSpeed = false;
                dragBob1 = dragBob2 = false;

                a1_v = a2_v = 0;
                trail.clear();
                clock.restart();
            }
        }

        sf::Vector2f mouse(sf::Mouse::getPosition(window));

        // ---------------- Slider Update ----------------
        auto updateSlider = [&](sf::RectangleShape& bar,
            float lo, float hi, float& v)
            {
                float x = clamp(mouse.x, bar.getPosition().x,
                    bar.getPosition().x + bar.getSize().x);

                float t = (x - bar.getPosition().x) / bar.getSize().x;
                v = lo + t * (hi - lo);
            };

        if (dragL1)
        {
            updateSlider(sliderL1, minLen_m, maxLen_m, L1_m);
            L1 = lengthToPixels(L1_m);
        }
        if (dragL2)
        {
            updateSlider(sliderL2, minLen_m, maxLen_m, L2_m);
            L2 = lengthToPixels(L2_m);
        }
        if (dragM1) updateSlider(sliderM1, minMass, maxMass, m1);
        if (dragM2) updateSlider(sliderM2, minMass, maxMass, m2);
        if (dragSpeed) updateSlider(sliderSpeed, minSpeed, maxSpeed, speed);

        // ---------------- Bob Dragging ----------------
        if (dragBob1)
        {
            sf::Vector2f d = mouse - origin;
            a1 = std::atan2(d.x, d.y);
            a2 = a1;
        }
        else if (dragBob2)
        {
            sf::Vector2f p1(origin.x + L1 * sin(a1), origin.y + L1 * cos(a1));
            sf::Vector2f d = mouse - p1;
            a2 = std::atan2(d.x, d.y);
        }
        else
        {
            // ---------------- Physics ----------------
            float dt = clock.restart().asSeconds() * speed;

            float num1 = -g * (2 * m1 + m2) * sin(a1);
            float num2 = -m2 * g * sin(a1 - 2 * a2);
            float num3 = -2 * sin(a1 - a2) * m2;
            float num4 = a2_v * a2_v * L2 +
                a1_v * a1_v * L1 * cos(a1 - a2);

            float den = L1 * (2 * m1 + m2 -
                m2 * cos(2 * a1 - 2 * a2));

            float a1_a = (num1 + num2 + num3 * num4) / den;

            num1 = 2 * sin(a1 - a2);
            num2 = a1_v * a1_v * L1 * (m1 + m2);
            num3 = g * (m1 + m2) * cos(a1);
            num4 = a2_v * a2_v * L2 * m2 * cos(a1 - a2);

            den = L2 * (2 * m1 + m2 -
                m2 * cos(2 * a1 - 2 * a2));

            float a2_a = (num1 * (num2 + num3 + num4)) / den;

            a1_v += a1_a * dt;
            a2_v += a2_a * dt;

            a1_v *= damping;
            a2_v *= damping;

            a1 += a1_v * dt;
            a2 += a2_v * dt;
        }

        // ---------------- Positions ----------------
        sf::Vector2f p1(origin.x + L1 * sin(a1), origin.y + L1 * cos(a1));
        sf::Vector2f p2(p1.x + L2 * sin(a2), p1.y + L2 * cos(a2));

        // ---------------- Trail ----------------
        if (!dragBob1 && !dragBob2 && trail.getVertexCount() < MAX_TRAIL_POINTS)
            trail.append(sf::Vertex(p2, sf::Color(255, 0, 0, 200)));

        for (std::size_t i = 0; i < trail.getVertexCount(); i++)
        {
            if (trail[i].color.a > 2)
                trail[i].color.a -= 2;
        }

        // ---------------- Knob Placement ----------------
        auto setKnob = [&](sf::CircleShape& k, sf::RectangleShape& b,
            float v, float lo, float hi)
            {
                float x = b.getPosition().x +
                    (v - lo) / (hi - lo) * b.getSize().x;

                k.setPosition(x, b.getPosition().y + b.getSize().y / 2.f);
            };

        setKnob(knobL1, sliderL1, L1_m, minLen_m, maxLen_m);
        setKnob(knobL2, sliderL2, L2_m, minLen_m, maxLen_m);
        setKnob(knobM1, sliderM1, m1, minMass, maxMass);
        setKnob(knobM2, sliderM2, m2, minMass, maxMass);
        setKnob(knobSpeed, sliderSpeed, speed, minSpeed, maxSpeed);

        // ---------------- Value Display ----------------
        // Rope length in meters with one decimal
        std::ostringstream sL1, sL2;
        sL1.precision(2);
        sL2.precision(2);
        sL1 << std::fixed << "Rope 1: " << L1_m << " m";
        sL2 << std::fixed << "Rope 2: " << L2_m << " m";

        textL1.setString(sL1.str());
        textL2.setString(sL2.str());

        std::ostringstream m1s, m2s;
        m1s << "Mass 1: " << (int)m1 << " g";
        m2s << "Mass 2: " << (int)m2 << " g";

        textM1.setString(m1s.str());
        textM2.setString(m2s.str());

        std::ostringstream sp;
        sp << "Speed: " << speed;
        textSpeed.setString(sp.str());

        // Angle display normalized to [0, 360)
        auto normalizeAngle = [](float deg)
            {
                float n = fmod(deg, 360.f);
                if (n < 0) n += 360.f;
                return n;
            };

        // Adjust angle so 0° = bob pointing down, angles increase clockwise
        float a1_deg = normalizeAngle(450.f - radToDeg(a1)); // 450 = 360 + 90
        float a2_deg = normalizeAngle(450.f - radToDeg(a2));

        std::ostringstream ang;
        ang << "Angle1: " << (int)a1_deg << "°\nAngle2: " << (int)a2_deg << "°";
        angleDisplay.setString(ang.str());

        // ---------------- Drawing ----------------
        window.clear();

        window.draw(trail);

        sf::Vertex rods[] =
        {
            sf::Vertex(origin), sf::Vertex(p1),
            sf::Vertex(p1), sf::Vertex(p2)
        };
        window.draw(rods, 4, sf::Lines);

        // Bob radius proportional to mass, min radius 5 px
        float radius1 = 5.f + m1 * 0.2f;
        float radius2 = 5.f + m2 * 0.2f;

        sf::CircleShape bob1(radius1);
        sf::CircleShape bob2(radius2);

        bob1.setOrigin(radius1, radius1);
        bob2.setOrigin(radius2, radius2);

        bob1.setPosition(p1);
        bob2.setPosition(p2);

        bob1.setFillColor(sf::Color::White);
        bob2.setFillColor(sf::Color::Red);

        window.draw(bob1);
        window.draw(bob2);

        // Sliders
        window.draw(sliderL1); window.draw(knobL1);
        window.draw(sliderL2); window.draw(knobL2);
        window.draw(sliderM1); window.draw(knobM1);
        window.draw(sliderM2); window.draw(knobM2);
        window.draw(sliderSpeed); window.draw(knobSpeed);

        // Text values
        window.draw(textL1);
        window.draw(textL2);
        window.draw(textM1);
        window.draw(textM2);
        window.draw(textSpeed);

        // Angle display
        window.draw(angleDisplay);

        window.display();
    }

    return 0;
}
