#pragma once
#include <SFML/Graphics.hpp>
#include <string>

namespace Entities {

    enum class PlayerState { Run, Jump, Crouch };

    class Player {
    public:
        Player();
        ~Player();

        void init();
        void handleInput();
        void update(float deltaTime);
        void draw(sf::RenderWindow& window);

        sf::FloatRect getBounds() const;
        sf::Vector2f getPosition() const;
        void setPosition(float x, float y);
        void setGrounded(bool grounded);
        PlayerState getState() const;
        bool isJumping() const;

    private:
        sf::Sprite  sprite;
        sf::Texture textureRun;
        sf::Texture textureJump;
        sf::Texture textureCrouch;

        sf::CircleShape shadow;

        PlayerState currentState;
        PlayerState previousState;

        sf::Vector2f velocity;
        float jumpForce;
        float gravity;
        bool  isGrounded;
        float groundY;

        int   currentFrame;
        float animationTimer;
        float frameDuration;
        int   currentFrameW;
        int   currentFrameH;
        int   currentTotalFrames;

        bool jumpKeyHeld;
        bool canDoubleJump;
        bool hasDoubleJumped;

        static const int RUN_FRAMES    = 8;
        static const int JUMP_FRAMES   = 8;
        static const int CROUCH_FRAMES = 8;

        void loadTextures();
        void updateAnimation(float deltaTime);
        void applyPhysics(float deltaTime);
        void setState(PlayerState newState);
    };

} // namespace Entities