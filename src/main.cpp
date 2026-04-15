#include <SFML/Graphics.hpp>
#include "Entities/Player.hpp"
#include <iostream>

int main() {
    // 1. Setup the Window (1280x720 is a good 16:9 starting point)
    sf::RenderWindow window(sf::VideoMode(1280, 720), "Lila's Escape - هربة الليل");
    window.setFramerateLimit(60);

    // 2. Initialize Player
    // Since we are using the namespace from the previous step
    Entities::Player player;

    // 3. Setup Clock for Delta Time (Essential for smooth movement)
    sf::Clock clock;

    // --- Main Game Loop ---
    while (window.isOpen()) {
        // Calculate Delta Time (time between frames)
        sf::Time dt = clock.restart();
        float deltaTime = dt.asSeconds();

        // A. Event Processing
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }

            // Escape key to exit (useful during development)
            if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
                window.close();
            }
        }

        // B. Update Logic
        // This handles input (Left, Right, Jump, Crouch) and physics internally
        player.update(deltaTime);

        // C. Rendering
        window.clear(sf::Color(20, 20, 25)); // Dark, atmospheric background color

        // Draw Player
        player.draw(window);

        window.display();
    }

    return 0;
}