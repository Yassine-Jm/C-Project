#pragma once
#include <SFML/Graphics.hpp>
#include <string>

namespace Entities {

    enum class PlayerState {
        Idle,
        Run,
        Jump,
        Crouch
    };

    class Player {
    public:
        Player();
        ~Player();

        void init();
        void handleInput();
        void update(float deltaTime);
        void draw(sf::RenderWindow& window);

        // Getters and Setters for your Levels/Collisions manager
        sf::FloatRect getBounds() const;
        sf::Vector2f getPosition() const;
        void setPosition(float x, float y);
        void setGrounded(bool grounded);
        PlayerState getState() const;

    private:
        sf::Sprite sprite;
        // Texture placeholders
        sf::Texture textureIdle;
        sf::Texture textureRun;
        sf::Texture textureJump;
        sf::Texture textureCrouch; 

        PlayerState currentState;

        // Movement & Physics
        sf::Vector2f velocity;
        float movementSpeed;
        float jumpForce;
        float gravity;
        bool isGrounded;
        bool isFacingRight;

        void loadTextures();
        void updateAnimation();
        void applyPhysics(float deltaTime);
    };

} // namespace Entities