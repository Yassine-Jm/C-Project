#include <SFML/Graphics.hpp>
#include <iostream>
#include <fstream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <algorithm>
#include "Entities/Player.hpp"
#include "Entities/Obstacle.hpp"

const int GAME_WIDTH  = 1600;
const int GAME_HEIGHT = 900;

float loadHighScore() {
    std::ifstream file("highscore.txt");
    float score = 0.0f;
    if (file.is_open()) file >> score;
    return score;
}

void saveHighScore(float newScore) {
    std::ofstream file("highscore.txt");
    if (file.is_open()) file << newScore;
}

enum class GameState { Menu, Playing, GameOver };

void centerText(sf::Text& text, sf::RectangleShape& box) {
    sf::FloatRect rect = text.getLocalBounds();
    text.setOrigin(rect.left + rect.width / 2.0f, rect.top + rect.height / 2.0f);
    text.setPosition(box.getPosition().x + box.getSize().x / 2.0f,
                     box.getPosition().y + box.getSize().y / 2.0f);
}

void centerTextAt(sf::Text& text, float x, float y) {
    sf::FloatRect rect = text.getLocalBounds();
    text.setOrigin(rect.left + rect.width / 2.0f, rect.top + rect.height / 2.0f);
    text.setPosition(x, y);
}

struct Button {
    sf::RectangleShape shadow;
    sf::RectangleShape box;
    sf::Text label;

    Button(const std::string& txt, sf::Font& font, sf::Vector2f pos, sf::Vector2f size) {
        shadow.setSize(size);
        shadow.setPosition(pos.x + 5, pos.y + 5);
        shadow.setFillColor(sf::Color(0, 0, 0, 150));

        box.setSize(size);
        box.setPosition(pos);
        box.setFillColor(sf::Color(40, 40, 50));
        box.setOutlineThickness(3);
        box.setOutlineColor(sf::Color::White);

        label.setFont(font);
        label.setString(txt);
        label.setCharacterSize(28);
        label.setFillColor(sf::Color::White);
        centerText(label, box);
    }

    bool contains(sf::Vector2f m) const { return box.getGlobalBounds().contains(m); }

    void update(sf::Vector2f mouse) {
        if (contains(mouse)) {
            box.setFillColor(sf::Color(80, 60, 120));
            box.setOutlineColor(sf::Color::Yellow);
            label.setFillColor(sf::Color::Yellow);
        } else {
            box.setFillColor(sf::Color(40, 40, 50));
            box.setOutlineColor(sf::Color::White);
            label.setFillColor(sf::Color::White);
        }
    }

    void draw(sf::RenderWindow& w) {
        w.draw(shadow);
        w.draw(box);
        w.draw(label);
    }
};

int main() {
    sf::RenderWindow window(
        sf::VideoMode(GAME_WIDTH, GAME_HEIGHT),
        "Lila's Escape",
        sf::Style::Titlebar | sf::Style::Close
    );
    window.setFramerateLimit(60);

    sf::View gameView(sf::FloatRect(0.f, 0.f, (float)GAME_WIDTH, (float)GAME_HEIGHT));
    window.setView(gameView);

    std::srand(static_cast<unsigned>(std::time(nullptr)));

    // ---------- FONT ----------
    sf::Font font;
    if (!font.loadFromFile("assets/fonts/Minecraftia-Regular.ttf")) {
        std::cerr << "Failed to load font\n";
        return -1;
    }

    // ---------- BACKGROUND ----------
    sf::Texture bgTexture1, bgTexture2;
    if (!bgTexture1.loadFromFile("assets/textures/back1.png"))
        std::cerr << "Failed to load back1.png\n";
    if (!bgTexture2.loadFromFile("assets/textures/back2.png"))
        std::cerr << "Failed to load back2.png\n";

    sf::Sprite background1(bgTexture1);
    sf::Sprite background2(bgTexture2);

    float bgScaleX1 = (float)GAME_WIDTH  / bgTexture1.getSize().x;
    float bgScaleY1 = (float)GAME_HEIGHT / bgTexture1.getSize().y;
    background1.setScale(bgScaleX1, bgScaleY1);

    float bgScaleX2 = (float)GAME_WIDTH  / bgTexture2.getSize().x;
    float bgScaleY2 = (float)GAME_HEIGHT / bgTexture2.getSize().y;
    background2.setScale(bgScaleX2, bgScaleY2);

    background1.setPosition(0.f, 0.f);
    background2.setPosition((float)GAME_WIDTH, 0.f);

    float bgScrollSpeed = 180.f;

    // ---------- STREET LEVEL ----------
    const float streetLevel = 800.f;

    // ---------- OBSTACLE TEXTURES ----------
    std::vector<sf::Texture> obstacleTextures;
    std::vector<std::string> obstacleFiles = {
        "assets/textures/obstacles/jump1ob.png",
        "assets/textures/obstacles/jump2ob.png",
        "assets/textures/obstacles/jump3ob.png"
    };

    for (const auto& file : obstacleFiles) {
        sf::Texture tex;
        if (tex.loadFromFile(file)) {
            obstacleTextures.push_back(std::move(tex));
            std::cout << "Loaded obstacle: " << file << "\n";
        } else {
            std::cerr << "Failed to load " << file << "\n";
        }
    }

    // ---------- PLAYER ----------
    Entities::Player player;
    player.setPosition(220.f, streetLevel);

    // ---------- OBSTACLES ----------
    std::vector<Entities::Obstacle> obstacles;
    float obstacleTimer = 0.f;
    float obstacleSpawnInterval = 2.0f;
    float scrollSpeed = 450.f;

    float score = 0.f;
    float highScore = loadHighScore();

    GameState state = GameState::Menu;

    // ---------- BUTTONS ----------
    Button playBtn ("PLAY",  font, {GAME_WIDTH/2.f - 130, 420}, {260, 70});
    Button quitBtn ("QUIT",  font, {GAME_WIDTH/2.f - 130, 520}, {260, 70});
    Button retryBtn("RETRY", font, {GAME_WIDTH/2.f - 130, 450}, {260, 70});
    Button menuBtn ("MENU",  font, {GAME_WIDTH/2.f - 130, 550}, {260, 70});

    // ---------- TEXTS ----------
    sf::Text title("LILA'S ESCAPE", font, 80);
    title.setFillColor(sf::Color(255, 220, 120));
    title.setOutlineColor(sf::Color::Black);
    title.setOutlineThickness(5);
    centerTextAt(title, GAME_WIDTH/2.f, 200.f);

    sf::Text subtitle("A run through the Medina", font, 28);
    subtitle.setFillColor(sf::Color::White);
    centerTextAt(subtitle, GAME_WIDTH/2.f, 290.f);

    sf::Text gameOverText("GAME OVER", font, 80);
    gameOverText.setFillColor(sf::Color(255, 80, 80));
    gameOverText.setOutlineColor(sf::Color::Black);
    gameOverText.setOutlineThickness(5);
    centerTextAt(gameOverText, GAME_WIDTH/2.f, 240.f);

    sf::Text scoreText("", font, 32);
    scoreText.setFillColor(sf::Color::White);
    scoreText.setOutlineColor(sf::Color::Black);
    scoreText.setOutlineThickness(3);
    scoreText.setPosition(25, 25);

    sf::Text highScoreText("", font, 26);
    highScoreText.setFillColor(sf::Color(255, 220, 120));
    highScoreText.setOutlineColor(sf::Color::Black);
    highScoreText.setOutlineThickness(2);
    highScoreText.setPosition(25, 75);

    sf::Clock clock;

    // ---------- MAIN LOOP ----------
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        if (dt > 0.05f) dt = 0.05f;

        sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));

        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();

            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left) {

                if (state == GameState::Menu) {
                    if (playBtn.contains(mouse)) {
                        obstacles.clear();
                        score = 0.f;
                        obstacleTimer = 0.f;
                        obstacleSpawnInterval = 2.0f;
                        scrollSpeed = 450.f;
                        player.setPosition(220.f, streetLevel);
                        state = GameState::Playing;
                    } else if (quitBtn.contains(mouse)) {
                        window.close();
                    }
                } else if (state == GameState::GameOver) {
                    if (retryBtn.contains(mouse)) {
                        obstacles.clear();
                        score = 0.f;
                        obstacleTimer = 0.f;
                        obstacleSpawnInterval = 2.0f;
                        scrollSpeed = 450.f;
                        player.setPosition(220.f, streetLevel);
                        state = GameState::Playing;
                    } else if (menuBtn.contains(mouse)) {
                        state = GameState::Menu;
                    }
                }
            }
        }

        if (state == GameState::Menu) {
            playBtn.update(mouse);
            quitBtn.update(mouse);
        } else if (state == GameState::GameOver) {
            retryBtn.update(mouse);
            menuBtn.update(mouse);
        }

        // ---------- GAME LOGIC ----------
        if (state == GameState::Playing) {
            // Scroll background
            background1.move(-bgScrollSpeed * dt, 0);
            background2.move(-bgScrollSpeed * dt, 0);
            if (background1.getPosition().x + GAME_WIDTH <= 0)
                background1.setPosition(background2.getPosition().x + GAME_WIDTH, 0);
            if (background2.getPosition().x + GAME_WIDTH <= 0)
                background2.setPosition(background1.getPosition().x + GAME_WIDTH, 0);

            // Update player
            player.update(dt);

            // Spawn obstacles
            obstacleTimer += dt;
            if (obstacleTimer >= obstacleSpawnInterval && !obstacleTextures.empty()) {
                obstacleTimer = 0.f;
                int index = std::rand() % obstacleTextures.size();
                const sf::Texture& tex = obstacleTextures[index];

                obstacles.emplace_back(tex, (float)GAME_WIDTH + 120.f, streetLevel);

                float minGap = 1.4f;
                float maxGap = 2.4f;
                obstacleSpawnInterval = minGap +
                    static_cast<float>(std::rand()) / RAND_MAX * (maxGap - minGap);
            }

            // Update obstacles
            for (auto& o : obstacles) o.update(dt, scrollSpeed);

            // Remove off-screen
            obstacles.erase(
                std::remove_if(obstacles.begin(), obstacles.end(),
                    [](const Entities::Obstacle& o){ return o.isOffScreen(); }),
                obstacles.end()
            );

            // ---------- COLLISION (only if player's feet hit obstacle) ----------
            sf::FloatRect pb = player.getBounds();
            for (auto& o : obstacles) {
                sf::FloatRect ob = o.getBounds();
                if (pb.intersects(ob)) {
                    // Check if player is ABOVE obstacle (successfully jumping over)
                    float playerBottom = pb.top + pb.height;
                    float obstacleTop  = ob.top;

                    // If player's feet are above obstacle top by a margin, they cleared it
                    if (playerBottom <= obstacleTop + 15.f) {
                        continue; // Safe jump — no game over
                    }

                    // Otherwise, collision = game over
                    if (score > highScore) {
                        highScore = score;
                        saveHighScore(highScore);
                    }
                    state = GameState::GameOver;
                    break;
                }
            }

            // Score & difficulty
            score += dt * 10.f;
            scrollSpeed  = std::min(800.f, 450.f + score * 0.6f);
            bgScrollSpeed = scrollSpeed * 0.4f;
        }

        // ---------- RENDER ----------
        window.clear(sf::Color(30, 20, 40));

        window.draw(background1);
        window.draw(background2);

        if (state == GameState::Menu) {
            sf::RectangleShape overlay(sf::Vector2f(GAME_WIDTH, GAME_HEIGHT));
            overlay.setFillColor(sf::Color(0, 0, 0, 120));
            window.draw(overlay);

            window.draw(title);
            window.draw(subtitle);
            playBtn.draw(window);
            quitBtn.draw(window);

            sf::Text hs("High Score: " + std::to_string((int)highScore), font, 28);
            hs.setFillColor(sf::Color(255, 220, 120));
            centerTextAt(hs, GAME_WIDTH/2.f, 640.f);
            window.draw(hs);
        }
        else if (state == GameState::Playing) {
            for (auto& o : obstacles) o.draw(window);
            player.draw(window);

            scoreText.setString("Score: " + std::to_string((int)score));
            highScoreText.setString("Best:  " + std::to_string((int)highScore));
            window.draw(scoreText);
            window.draw(highScoreText);
        }
        else if (state == GameState::GameOver) {
            for (auto& o : obstacles) o.draw(window);
            player.draw(window);

            sf::RectangleShape overlay(sf::Vector2f(GAME_WIDTH, GAME_HEIGHT));
            overlay.setFillColor(sf::Color(0, 0, 0, 160));
            window.draw(overlay);

            window.draw(gameOverText);

            sf::Text s("Score: " + std::to_string((int)score), font, 36);
            s.setFillColor(sf::Color::White);
            centerTextAt(s, GAME_WIDTH/2.f, 350.f);
            window.draw(s);

            sf::Text hs("High Score: " + std::to_string((int)highScore), font, 30);
            hs.setFillColor(sf::Color(255, 220, 120));
            centerTextAt(hs, GAME_WIDTH/2.f, 400.f);
            window.draw(hs);

            retryBtn.draw(window);
            menuBtn.draw(window);
        }

        window.display();
    }

    return 0;
}