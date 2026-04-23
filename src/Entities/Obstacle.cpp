#include "Entities/Obstacle.hpp"
#include <iostream>

namespace Entities {

    Obstacle::Obstacle(const sf::Texture& texture, float startX, float streetLevel)
        : useFallback(false)
    {
        if (texture.getSize().x == 0 || texture.getSize().y == 0) {
            useFallback = true;
            fallback.setSize(sf::Vector2f(110.f, 140.f));
            fallback.setFillColor(sf::Color(220, 60, 60));
            fallback.setOutlineColor(sf::Color::Black);
            fallback.setOutlineThickness(3.f);
            fallback.setOrigin(55.f, 140.f);
            fallback.setPosition(startX, streetLevel);
            return;
        }

        sprite.setTexture(texture);

        // Obstacle height ~150px (smaller than player, so jumpable)
        const float TARGET_HEIGHT = 150.f;
        float scale = TARGET_HEIGHT / texture.getSize().y;
        sprite.setScale(scale, scale);

        float w = sprite.getLocalBounds().width;
        float h = sprite.getLocalBounds().height;
        sprite.setOrigin(w / 2.f, h);

        sprite.setPosition(startX, streetLevel);
    }

    void Obstacle::update(float deltaTime, float speed) {
        if (useFallback) fallback.move(-speed * deltaTime, 0.f);
        else             sprite.move(-speed * deltaTime, 0.f);
    }

    void Obstacle::draw(sf::RenderWindow& window) {
        if (useFallback) window.draw(fallback);
        else             window.draw(sprite);
    }

    sf::FloatRect Obstacle::getBounds() const {
        sf::FloatRect b = useFallback ? fallback.getGlobalBounds()
                                      : sprite.getGlobalBounds();
        // Tight hitbox — only the core of obstacle triggers game over
        float shrinkX = b.width  * 0.20f;
        float shrinkY = b.height * 0.05f;
        b.left   += shrinkX;
        b.width  -= shrinkX * 2.f;
        b.top    += shrinkY;
        b.height -= shrinkY * 2.f;
        return b;
    }

    bool Obstacle::isOffScreen() const {
        float x = useFallback ? fallback.getPosition().x : sprite.getPosition().x;
        float w = useFallback ? fallback.getGlobalBounds().width
                              : sprite.getGlobalBounds().width;
        return (x + w < -100.f);
    }
}