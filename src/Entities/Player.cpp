#include "Entities/Player.hpp"
#include <iostream>

namespace Entities {

    static const float LILA_TARGET_HEIGHT = 180.f;

    Player::Player()
        : currentState(PlayerState::Run),
          previousState(PlayerState::Run),
          velocity(0.f, 0.f),
          jumpForce(1200.f),
          gravity(2800.f),
          isGrounded(true),
          groundY(700.f),
          currentFrame(0),
          animationTimer(0.f),
          frameDuration(0.08f),
          currentFrameW(0),
          currentFrameH(0),
          currentTotalFrames(RUN_FRAMES),
          jumpKeyHeld(false),
          canDoubleJump(true),
          hasDoubleJumped(false)
    {
        init();
    }

    Player::~Player() {}

    void Player::init() {
        loadTextures();

        std::cout << "=== PLAYER DEBUG ===\n";
        std::cout << "Run size: " << textureRun.getSize().x << "x"
                  << textureRun.getSize().y << "\n";
        std::cout << "====================\n";

        sprite.setTexture(textureRun);
        currentTotalFrames = RUN_FRAMES;
        currentFrameW = textureRun.getSize().x / RUN_FRAMES;
        currentFrameH = textureRun.getSize().y;

        sprite.setTextureRect(sf::IntRect(0, 0, currentFrameW, currentFrameH));

        float scale = LILA_TARGET_HEIGHT / (float)currentFrameH;
        sprite.setScale(scale, scale);

        sprite.setOrigin(currentFrameW / 2.f, (float)currentFrameH);
        sprite.setPosition(200.f, groundY);

        shadow.setRadius(40.f);
        shadow.setScale(1.2f, 0.35f);
        shadow.setFillColor(sf::Color(0, 0, 0, 100));
        shadow.setOrigin(40.f, 40.f);
    }

    void Player::loadTextures() {
        if (!textureRun.loadFromFile("assets/textures/player/Run.png"))
            std::cerr << "Failed to load Run.png\n";
        if (!textureJump.loadFromFile("assets/textures/player/Jump.png"))
            std::cerr << "Failed to load Jump.png\n";
        if (!textureCrouch.loadFromFile("assets/textures/player/Crouch.png"))
            std::cerr << "Failed to load Crouch.png\n";
    }

    void Player::setState(PlayerState newState) {
        if (currentState == newState) return;

        previousState = currentState;
        currentState = newState;
        currentFrame = 0;
        animationTimer = 0.f;

        switch (newState) {
            case PlayerState::Run:
                sprite.setTexture(textureRun);
                currentTotalFrames = RUN_FRAMES;
                currentFrameW = textureRun.getSize().x / RUN_FRAMES;
                currentFrameH = textureRun.getSize().y;
                frameDuration = 0.07f;
                break;
            case PlayerState::Jump:
                sprite.setTexture(textureJump);
                currentTotalFrames = JUMP_FRAMES;
                currentFrameW = textureJump.getSize().x / JUMP_FRAMES;
                currentFrameH = textureJump.getSize().y;
                frameDuration = 0.10f;
                break;
            case PlayerState::Crouch:
                sprite.setTexture(textureCrouch);
                currentTotalFrames = CROUCH_FRAMES;
                currentFrameW = textureCrouch.getSize().x / CROUCH_FRAMES;
                currentFrameH = textureCrouch.getSize().y;
                frameDuration = 0.09f;
                break;
        }

        float scale = LILA_TARGET_HEIGHT / (float)currentFrameH;
        sprite.setScale(scale, scale);

        sprite.setOrigin(currentFrameW / 2.f, (float)currentFrameH);
        sprite.setTextureRect(sf::IntRect(0, 0, currentFrameW, currentFrameH));
    }

    void Player::handleInput() {
        bool jumpPressed = sf::Keyboard::isKeyPressed(sf::Keyboard::Space) ||
                           sf::Keyboard::isKeyPressed(sf::Keyboard::Up) ||
                           sf::Keyboard::isKeyPressed(sf::Keyboard::W);

        bool crouchPressed = sf::Keyboard::isKeyPressed(sf::Keyboard::Down) ||
                             sf::Keyboard::isKeyPressed(sf::Keyboard::S);

        if (jumpPressed && !jumpKeyHeld) {
            if (isGrounded) {
                velocity.y = -jumpForce;
                isGrounded = false;
                hasDoubleJumped = false;
                setState(PlayerState::Jump);
            } else if (canDoubleJump && !hasDoubleJumped) {
                velocity.y = -jumpForce * 0.85f;
                hasDoubleJumped = true;
                currentFrame = 0;
                animationTimer = 0.f;
            }
        }
        jumpKeyHeld = jumpPressed;

        if (!jumpPressed && velocity.y < -500.f) velocity.y = -500.f;

        if (isGrounded) {
            if (crouchPressed) setState(PlayerState::Crouch);
            else setState(PlayerState::Run);
        }
    }

    void Player::applyPhysics(float deltaTime) {
        velocity.y += gravity * deltaTime;
        sprite.move(0.f, velocity.y * deltaTime);

        if (sprite.getPosition().y >= groundY) {
            sprite.setPosition(sprite.getPosition().x, groundY);
            velocity.y = 0.f;
            if (!isGrounded) {
                isGrounded = true;
                hasDoubleJumped = false;
            }
        }
    }

    void Player::updateAnimation(float deltaTime) {
        animationTimer += deltaTime;
        if (animationTimer >= frameDuration) {
            animationTimer = 0.f;
            currentFrame++;

            if (currentState == PlayerState::Jump) {
                if (currentFrame >= currentTotalFrames)
                    currentFrame = currentTotalFrames - 1;
            } else {
                if (currentFrame >= currentTotalFrames)
                    currentFrame = 0;
            }

            sprite.setTextureRect(sf::IntRect(
                currentFrame * currentFrameW, 0,
                currentFrameW, currentFrameH
            ));
        }
    }

    void Player::update(float deltaTime) {
        handleInput();
        applyPhysics(deltaTime);
        updateAnimation(deltaTime);

        shadow.setPosition(sprite.getPosition().x, groundY - 5.f);
    }

    void Player::draw(sf::RenderWindow& window) {
        window.draw(shadow);
        window.draw(sprite);
    }

    sf::FloatRect Player::getBounds() const {
        sf::FloatRect b = sprite.getGlobalBounds();

        float shrinkX = b.width  * 0.30f;
        float shrinkY = b.height * 0.08f;

        b.left   += shrinkX;
        b.width  -= shrinkX * 2.f;
        b.top    += shrinkY;
        b.height -= shrinkY * 2.f;

        if (currentState == PlayerState::Crouch) {
            float crouchShrink = b.height * 0.40f;
            b.top    += crouchShrink;
            b.height -= crouchShrink;
        }

        return b;
    }

    sf::Vector2f Player::getPosition() const { return sprite.getPosition(); }

    void Player::setPosition(float x, float y) {
        sprite.setPosition(x, y);
        groundY = y;
        velocity = sf::Vector2f(0.f, 0.f);
        isGrounded = true;
        hasDoubleJumped = false;
        setState(PlayerState::Run);
    }

    void Player::setGrounded(bool grounded) { isGrounded = grounded; }
    PlayerState Player::getState() const { return currentState; }
    bool Player::isJumping() const { return !isGrounded; }

} // namespace Entities