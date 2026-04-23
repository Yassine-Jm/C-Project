#pragma once
#include <SFML/Graphics.hpp>

namespace Entities {
    class Obstacle {
    public:
        Obstacle(const sf::Texture& texture, float startX, float streetLevel);

        void update(float deltaTime, float speed);
        void draw(sf::RenderWindow& window);

        sf::FloatRect getBounds() const;
        bool isOffScreen() const;

    private:
        sf::Sprite sprite;
        sf::RectangleShape fallback;
        bool useFallback;
    };
}