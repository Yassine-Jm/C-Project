#include "Entities/Player.hpp"
#include <iostream>

namespace Entities {

Player::Player() :
    movementSpeed(250.0f),
    jumpForce(-500.0f),
    gravity(980.0f),
    isGrounded(false),
    isFacingRight(true),
    currentState(PlayerState::Idle)
{
    init();
}

Player::~Player() {}

void Player::init() {
    loadTextures();
    sprite.setTexture(textureIdle);
    
    // Set the origin to the center of the sprite to make flipping easier
    sf::FloatRect bounds = sprite.getLocalBounds();
    sprite.setOrigin(bounds.width / 2.0f, bounds.height / 2.0f);
    
    // Default starting position
    sprite.setPosition(100.f, 300.f);
}

void Player::loadTextures() {
    // Make sure the paths match your VSCode setup relative to the executable
    if (!textureIdle.loadFromFile("assets/textures/Idle.png")) {
        std::cerr << "Error: Could not load Idle.png\n";
    }
    if (!textureRun.loadFromFile("assets/textures/Run.png")) {
        std::cerr << "Error: Could not load Run.png\n";
    }
    if (!textureJump.loadFromFile("assets/textures/Jump.png")) {
        std::cerr << "Error: Could not load Jump.png\n";
    }
    // Matching the typo in your provided file tree (Croush.png)
    if (!textureCrouch.loadFromFile("assets/textures/Croush.png")) {
        std::cerr << "Error: Could not load Croush.png\n";
    }
}

void Player::handleInput() {
    velocity.x = 0.f;

    // Stealth / Crouch mechanic
    bool isCrouching = sf::Keyboard::isKeyPressed(sf::Keyboard::Down) || 
                       sf::Keyboard::isKeyPressed(sf::Keyboard::S);

    if (isCrouching && isGrounded) {
        currentState = PlayerState::Crouch;
        // Lila moves slower or not at all while hiding/crouching
        velocity.x = 0.f; 
    } 
    else {
        // Horizontal Movement
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right) || sf::Keyboard::isKeyPressed(sf::Keyboard::D)) {
            velocity.x = movementSpeed;
            isFacingRight = true;
        }
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left) || sf::Keyboard::isKeyPressed(sf::Keyboard::A)) {
            velocity.x = -movementSpeed;
            isFacingRight = false;
        }

        // Jumping
        if ((sf::Keyboard::isKeyPressed(sf::Keyboard::Up) || 
             sf::Keyboard::isKeyPressed(sf::Keyboard::W) || 
             sf::Keyboard::isKeyPressed(sf::Keyboard::Space)) && isGrounded) {
            velocity.y = jumpForce;
            isGrounded = false;
        }
    }

    // Determine current state based on velocity
    if (!isGrounded) {
        currentState = PlayerState::Jump;
    } else if (!isCrouching) {
        if (velocity.x != 0.f) {
            currentState = PlayerState::Run;
        } else {
            currentState = PlayerState::Idle;
        }
    }
}

void Player::applyPhysics(float deltaTime) {
    // Apply gravity
    if (!isGrounded) {
        velocity.y += gravity * deltaTime;
    }

    // Move Lila
    sprite.move(velocity * deltaTime);

    // TODO: Remove this placeholder floor once you implement your Map/Level Collisions
    if (sprite.getPosition().y >= 500.f) {
        sprite.setPosition(sprite.getPosition().x, 500.f);
        velocity.y = 0.f;
        isGrounded = true;
    }
}

void Player::updateAnimation() {
    // Flip sprite depending on direction
    if (isFacingRight) {
        sprite.setScale(1.f, 1.f);
    } else {
        sprite.setScale(-1.f, 1.f);
    }

    // Swap textures based on current state (Note: For animated spritesheets later, you will update Rects here)
    switch (currentState) {
        case PlayerState::Idle:
            sprite.setTexture(textureIdle);
            break;
        case PlayerState::Run:
            sprite.setTexture(textureRun);
            break;
        case PlayerState::Jump:
            sprite.setTexture(textureJump);
            break;
        case PlayerState::Crouch:
            sprite.setTexture(textureCrouch);
            break;
    }
}

void Player::update(float deltaTime) {
    handleInput();
    applyPhysics(deltaTime);
    updateAnimation();
}

void Player::draw(sf::RenderWindow& window) {
    window.draw(sprite);
}

// Getters and Setters
sf::FloatRect Player::getBounds() const { return sprite.getGlobalBounds(); }
sf::Vector2f Player::getPosition() const { return sprite.getPosition(); }
void Player::setPosition(float x, float y) { sprite.setPosition(x, y); }
void Player::setGrounded(bool grounded) { isGrounded = grounded; }
PlayerState Player::getState() const { return currentState; }

} // namespace Entities