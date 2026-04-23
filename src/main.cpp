#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <iostream>
#include <fstream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <algorithm>
#include "Entities/Player.hpp"
#include "Entities/Obstacle.hpp"

const int GAME_WIDTH  = 1280;
const int GAME_HEIGHT = 720;
const int WIN_SCORE   = 500;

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

enum class GameState { Menu, Story, Playing, GameOver, Victory };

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
        label.setCharacterSize(22);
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

    void setPosition(float x, float y) {
        box.setPosition(x, y);
        shadow.setPosition(x + 5, y + 5);
        centerText(label, box);
    }

    void draw(sf::RenderWindow& w) {
        w.draw(shadow);
        w.draw(box);
        w.draw(label);
    }
};

std::string wrapText(const std::string& text, sf::Font& font, unsigned charSize, float maxWidth) {
    std::string result;
    std::string currentLine;
    std::string word;
    sf::Text tester("", font, charSize);

    for (size_t i = 0; i <= text.size(); ++i) {
        char c = (i < text.size()) ? text[i] : ' ';
        if (c == ' ' || c == '\n') {
            std::string testLine = currentLine.empty() ? word : currentLine + " " + word;
            tester.setString(testLine);
            if (tester.getLocalBounds().width > maxWidth) {
                result += currentLine + "\n";
                currentLine = word;
            } else {
                currentLine = testLine;
            }
            word.clear();
            if (c == '\n') {
                result += currentLine + "\n";
                currentLine.clear();
            }
        } else {
            word += c;
        }
    }
    result += currentLine;
    return result;
}

void drawHeart(sf::RenderWindow& window, float x, float y, float size, sf::Color color) {
    sf::ConvexShape heart;
    heart.setPointCount(10);
    float s = size / 40.f;
    heart.setPoint(0, sf::Vector2f(20 * s,  8 * s));
    heart.setPoint(1, sf::Vector2f(14 * s,  2 * s));
    heart.setPoint(2, sf::Vector2f( 6 * s,  2 * s));
    heart.setPoint(3, sf::Vector2f( 2 * s,  8 * s));
    heart.setPoint(4, sf::Vector2f( 2 * s, 16 * s));
    heart.setPoint(5, sf::Vector2f(20 * s, 36 * s));
    heart.setPoint(6, sf::Vector2f(38 * s, 16 * s));
    heart.setPoint(7, sf::Vector2f(38 * s,  8 * s));
    heart.setPoint(8, sf::Vector2f(34 * s,  2 * s));
    heart.setPoint(9, sf::Vector2f(26 * s,  2 * s));

    heart.setPosition(x, y);
    heart.setFillColor(color);
    heart.setOutlineThickness(2);
    heart.setOutlineColor(sf::Color::Black);
    window.draw(heart);
}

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

    sf::Font font;
    if (!font.loadFromFile("assets/fonts/Minecraftia-Regular.ttf")) {
        std::cerr << "Failed to load font\n";
        return -1;
    }

    sf::Music storyMusic;
    bool storyMusicLoaded = storyMusic.openFromFile("assets/audio/music/Vast Horizon.wav");
    if (!storyMusicLoaded) {
        std::cerr << "Failed to load Vast Horizon.wav\n";
    } else {
        storyMusic.setLoop(true);
        storyMusic.setVolume(50.f);
    }

    sf::SoundBuffer jumpBuffer, gameoverBuffer, loseheartBuffer, footstepsBuffer;
    bool jumpLoaded      = jumpBuffer.loadFromFile("assets/audio/sfx/jump.wav");
    bool gameoverLoaded  = gameoverBuffer.loadFromFile("assets/audio/sfx/gameover.wav");
    bool loseheartLoaded = loseheartBuffer.loadFromFile("assets/audio/sfx/loseheart.wav");
    bool footstepsLoaded = footstepsBuffer.loadFromFile("assets/audio/sfx/footsteps.wav");

    if (!jumpLoaded)      std::cerr << "Failed to load jump.wav\n";
    if (!gameoverLoaded)  std::cerr << "Failed to load gameover.wav\n";
    if (!loseheartLoaded) std::cerr << "Failed to load loseheart.wav\n";
    if (!footstepsLoaded) std::cerr << "Failed to load footsteps.wav\n";

    sf::Sound jumpSound, gameoverSound, loseheartSound, footstepsSound;
    if (jumpLoaded)      jumpSound.setBuffer(jumpBuffer);
    if (gameoverLoaded)  gameoverSound.setBuffer(gameoverBuffer);
    if (loseheartLoaded) loseheartSound.setBuffer(loseheartBuffer);
    if (footstepsLoaded) {
        footstepsSound.setBuffer(footstepsBuffer);
        footstepsSound.setLoop(true);
        footstepsSound.setVolume(40.f);
    }

    jumpSound.setVolume(70.f);
    gameoverSound.setVolume(80.f);
    loseheartSound.setVolume(75.f);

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

    float bgScrollSpeed = 150.f;

    const float streetLevel = 700.f;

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
        } else {
            std::cerr << "Failed to load " << file << "\n";
        }
    }

    Entities::Player player;
    player.setPosition(200.f, streetLevel);

    std::vector<Entities::Obstacle> obstacles;
    float obstacleTimer = 0.f;
    float obstacleSpawnInterval = 2.0f;
    float scrollSpeed = 400.f;

    float score = 0.f;
    float highScore = loadHighScore();

    int lives = 3;
    float invincibilityTimer = 0.f;
    const float INVINCIBILITY_DURATION = 1.5f;
    bool isFlashing = false;
    bool gameoverSoundPlayed = false;

    GameState state = GameState::Menu;

    std::vector<std::string> storyPages = {
        "Dans un petit village perdu entre les montagnes de l'Atlas "
        "et le silence du desert...",

        "Lila a 12 ans. Elle aime les etoiles, les livres, "
        "et reve d'aller a l'ecole en ville.",

        "Mais ce matin-la, sa mere lui a mis son plus beau caftan. "
        "Son pere n'a pas croise son regard. "
        "Et des hommes qu'elle ne connait pas sont venus boire le the dans le salon.",

        "Elle a compris.",

        "Cette nuit, avant que la lune disparaisse, Lila doit fuir. "
        "A travers les ruelles, les oliviers, les collines. Loin. Tres loin.",

        "Chaque pas est un choix. Chaque point est une liberte. "
        "Atteins 500 points pour aider Lila a rejoindre sa nouvelle vie.\n\n"
        "Parce que certaines filles ne peuvent compter que sur elles-memes."
    };

    int currentPage = 0;
    std::string displayedText = "";
    float typewriterTimer = 0.f;
    float typewriterSpeed = 0.03f;
    size_t charIndex = 0;

    Button playBtn   ("JOUER",    font, {GAME_WIDTH/2.f - 110, 320}, {220, 60});
    Button quitBtn   ("QUITTER",  font, {GAME_WIDTH/2.f - 110, 400}, {220, 60});
    Button retryBtn  ("REJOUER",  font, {GAME_WIDTH/2.f - 110, 360}, {220, 60});
    Button menuBtn   ("MENU",     font, {GAME_WIDTH/2.f - 110, 440}, {220, 60});
    Button nextBtn   ("SUIVANT >",font, {GAME_WIDTH - 240.f, GAME_HEIGHT - 90.f}, {200, 55});
    Button skipBtn   ("PASSER",   font, {40.f, GAME_HEIGHT - 90.f}, {160, 55});

    // Victory buttons (side by side at bottom)
    Button victoryRetryBtn("REJOUER", font, {GAME_WIDTH/2.f - 250.f, 610.f}, {220, 60});
    Button victoryMenuBtn ("MENU",    font, {GAME_WIDTH/2.f + 30.f,  610.f}, {220, 60});

    sf::Text title("LES AILES DE LILA", font, 64);
    title.setFillColor(sf::Color(255, 220, 120));
    title.setOutlineColor(sf::Color::Black);
    title.setOutlineThickness(4);
    centerTextAt(title, GAME_WIDTH/2.f, 150.f);

    sf::Text subtitle("Une course vers la liberte", font, 22);
    subtitle.setFillColor(sf::Color::White);
    centerTextAt(subtitle, GAME_WIDTH/2.f, 220.f);

    sf::Text gameOverText("PARTIE TERMINEE", font, 60);
    gameOverText.setFillColor(sf::Color(255, 80, 80));
    gameOverText.setOutlineColor(sf::Color::Black);
    gameOverText.setOutlineThickness(4);
    centerTextAt(gameOverText, GAME_WIDTH/2.f, 180.f);

    sf::Text scoreText("", font, 26);
    scoreText.setFillColor(sf::Color::White);
    scoreText.setOutlineColor(sf::Color::Black);
    scoreText.setOutlineThickness(2);
    scoreText.setPosition(20, 20);

    sf::Text highScoreText("", font, 22);
    highScoreText.setFillColor(sf::Color(255, 220, 120));
    highScoreText.setOutlineColor(sf::Color::Black);
    highScoreText.setOutlineThickness(2);
    highScoreText.setPosition(20, 55);

    sf::Text storyTitle("L'HISTOIRE DE LILA", font, 44);
    storyTitle.setFillColor(sf::Color(255, 220, 120));
    storyTitle.setOutlineColor(sf::Color::Black);
    storyTitle.setOutlineThickness(3);
    centerTextAt(storyTitle, GAME_WIDTH/2.f, 80.f);

    sf::Text storyBody("", font, 26);
    storyBody.setFillColor(sf::Color::White);
    storyBody.setOutlineColor(sf::Color::Black);
    storyBody.setOutlineThickness(2);

    sf::Text pageIndicator("", font, 18);
    pageIndicator.setFillColor(sf::Color(200, 200, 200));

    sf::Clock clock;

    auto startStory = [&]() {
        currentPage = 0;
        displayedText = "";
        charIndex = 0;
        typewriterTimer = 0.f;
        if (storyMusicLoaded) storyMusic.play();
    };

    auto startGame = [&]() {
        obstacles.clear();
        score = 0.f;
        obstacleTimer = 0.f;
        obstacleSpawnInterval = 2.0f;
        scrollSpeed = 400.f;
        lives = 3;
        invincibilityTimer = 0.f;
        isFlashing = false;
        gameoverSoundPlayed = false;
        player.setPosition(200.f, streetLevel);
        state = GameState::Playing;

        if (storyMusicLoaded) storyMusic.stop();
        if (footstepsLoaded) footstepsSound.play();
    };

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
                        startStory();
                        state = GameState::Story;
                    } else if (quitBtn.contains(mouse)) {
                        window.close();
                    }
                }
                else if (state == GameState::Story) {
                    std::string wrapped = wrapText(storyPages[currentPage], font, 26, GAME_WIDTH - 200.f);

                    if (nextBtn.contains(mouse)) {
                        if (charIndex < wrapped.size()) {
                            displayedText = wrapped;
                            charIndex = wrapped.size();
                        } else {
                            currentPage++;
                            if (currentPage >= (int)storyPages.size()) {
                                startGame();
                            } else {
                                displayedText = "";
                                charIndex = 0;
                                typewriterTimer = 0.f;
                            }
                        }
                    }
                    else if (skipBtn.contains(mouse)) {
                        startGame();
                    }
                }
                else if (state == GameState::GameOver) {
                    if (retryBtn.contains(mouse)) {
                        startGame();
                    } else if (menuBtn.contains(mouse)) {
                        if (footstepsLoaded) footstepsSound.stop();
                        state = GameState::Menu;
                    }
                }
                else if (state == GameState::Victory) {
                    if (victoryRetryBtn.contains(mouse)) {
                        startGame();
                    } else if (victoryMenuBtn.contains(mouse)) {
                        if (footstepsLoaded) footstepsSound.stop();
                        state = GameState::Menu;
                    }
                }
            }

            if (event.type == sf::Event::KeyPressed) {
                if (state == GameState::Story) {
                    if (event.key.code == sf::Keyboard::Escape) {
                        startGame();
                    }
                    else if (event.key.code == sf::Keyboard::Space ||
                             event.key.code == sf::Keyboard::Enter) {
                        std::string wrapped = wrapText(storyPages[currentPage], font, 26, GAME_WIDTH - 200.f);
                        if (charIndex < wrapped.size()) {
                            displayedText = wrapped;
                            charIndex = wrapped.size();
                        } else {
                            currentPage++;
                            if (currentPage >= (int)storyPages.size()) {
                                startGame();
                            } else {
                                displayedText = "";
                                charIndex = 0;
                                typewriterTimer = 0.f;
                            }
                        }
                    }
                }
                if (state == GameState::Playing) {
                    if (event.key.code == sf::Keyboard::Space ||
                        event.key.code == sf::Keyboard::Up ||
                        event.key.code == sf::Keyboard::W) {
                        if (!player.isJumping() && jumpLoaded) {
                            jumpSound.play();
                        }
                    }
                }
            }
        }

        if (state == GameState::Menu) {
            playBtn.update(mouse);
            quitBtn.update(mouse);
        } else if (state == GameState::Story) {
            nextBtn.update(mouse);
            skipBtn.update(mouse);
        } else if (state == GameState::GameOver) {
            retryBtn.update(mouse);
            menuBtn.update(mouse);
        } else if (state == GameState::Victory) {
            victoryRetryBtn.update(mouse);
            victoryMenuBtn.update(mouse);
        }

        if (state == GameState::Story) {
            std::string wrapped = wrapText(storyPages[currentPage], font, 26, GAME_WIDTH - 200.f);

            typewriterTimer += dt;
            if (typewriterTimer >= typewriterSpeed && charIndex < wrapped.size()) {
                typewriterTimer = 0.f;
                displayedText += wrapped[charIndex];
                charIndex++;
            }
        }

        if (state == GameState::Playing) {
            background1.move(-bgScrollSpeed * dt, 0);
            background2.move(-bgScrollSpeed * dt, 0);
            if (background1.getPosition().x + GAME_WIDTH <= 0)
                background1.setPosition(background2.getPosition().x + GAME_WIDTH, 0);
            if (background2.getPosition().x + GAME_WIDTH <= 0)
                background2.setPosition(background1.getPosition().x + GAME_WIDTH, 0);

            player.update(dt);

            if (footstepsLoaded) {
                if (player.isJumping() && footstepsSound.getStatus() == sf::Sound::Playing) {
                    footstepsSound.pause();
                } else if (!player.isJumping() && footstepsSound.getStatus() != sf::Sound::Playing) {
                    footstepsSound.play();
                }
            }

            obstacleTimer += dt;
            if (obstacleTimer >= obstacleSpawnInterval && !obstacleTextures.empty()) {
                obstacleTimer = 0.f;
                int index = std::rand() % obstacleTextures.size();
                const sf::Texture& tex = obstacleTextures[index];

                obstacles.emplace_back(tex, (float)GAME_WIDTH + 100.f, streetLevel);

                float minGap = 1.4f;
                float maxGap = 2.4f;
                obstacleSpawnInterval = minGap +
                    static_cast<float>(std::rand()) / RAND_MAX * (maxGap - minGap);
            }

            for (auto& o : obstacles) o.update(dt, scrollSpeed);

            obstacles.erase(
                std::remove_if(obstacles.begin(), obstacles.end(),
                    [](const Entities::Obstacle& o){ return o.isOffScreen(); }),
                obstacles.end()
            );

            if (invincibilityTimer > 0.f) {
                invincibilityTimer -= dt;
                isFlashing = (static_cast<int>(invincibilityTimer * 10) % 2 == 0);
                if (invincibilityTimer <= 0.f) {
                    isFlashing = false;
                }
            }

            if (invincibilityTimer <= 0.f) {
                sf::FloatRect pb = player.getBounds();
                for (auto& o : obstacles) {
                    sf::FloatRect ob = o.getBounds();
                    if (pb.intersects(ob)) {
                        float playerBottom = pb.top + pb.height;
                        float obstacleTop  = ob.top;

                        if (playerBottom <= obstacleTop + 15.f) {
                            continue;
                        }

                        lives--;
                        invincibilityTimer = INVINCIBILITY_DURATION;

                        if (loseheartLoaded) loseheartSound.play();

                        if (lives <= 0) {
                            if (score > highScore) {
                                highScore = score;
                                saveHighScore(highScore);
                            }
                            if (footstepsLoaded) footstepsSound.stop();
                            if (gameoverLoaded && !gameoverSoundPlayed) {
                                gameoverSound.play();
                                gameoverSoundPlayed = true;
                            }
                            state = GameState::GameOver;
                        }
                        break;
                    }
                }
            }

            score += dt * 10.f;
            scrollSpeed  = std::min(750.f, 400.f + score * 0.6f);
            bgScrollSpeed = scrollSpeed * 0.4f;

            if (score >= WIN_SCORE) {
                if (score > highScore) {
                    highScore = score;
                    saveHighScore(highScore);
                }
                if (footstepsLoaded) footstepsSound.stop();
                state = GameState::Victory;
            }
        }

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

            sf::Text hs("Meilleur score: " + std::to_string((int)highScore), font, 22);
            hs.setFillColor(sf::Color(255, 220, 120));
            centerTextAt(hs, GAME_WIDTH/2.f, 500.f);
            window.draw(hs);
        }
        else if (state == GameState::Story) {
            sf::RectangleShape overlay(sf::Vector2f(GAME_WIDTH, GAME_HEIGHT));
            overlay.setFillColor(sf::Color(0, 0, 0, 180));
            window.draw(overlay);

            sf::RectangleShape frame(sf::Vector2f(GAME_WIDTH - 120.f, GAME_HEIGHT - 200.f));
            frame.setPosition(60.f, 130.f);
            frame.setFillColor(sf::Color(20, 15, 30, 200));
            frame.setOutlineColor(sf::Color(255, 220, 120));
            frame.setOutlineThickness(3);
            window.draw(frame);

            window.draw(storyTitle);

            storyBody.setString(displayedText);
            storyBody.setPosition(100.f, 180.f);
            window.draw(storyBody);

            pageIndicator.setString("Page " + std::to_string(currentPage + 1) +
                                    " / " + std::to_string(storyPages.size()));
            centerTextAt(pageIndicator, GAME_WIDTH/2.f, GAME_HEIGHT - 110.f);
            window.draw(pageIndicator);

            nextBtn.draw(window);
            skipBtn.draw(window);

            sf::Text hint("ESPACE / ENTREE pour continuer, ECHAP pour passer", font, 16);
            hint.setFillColor(sf::Color(180, 180, 180));
            centerTextAt(hint, GAME_WIDTH/2.f, GAME_HEIGHT - 30.f);
            window.draw(hint);
        }
        else if (state == GameState::Playing) {
            for (auto& o : obstacles) o.draw(window);

            if (!isFlashing) {
                player.draw(window);
            }

            scoreText.setString("Score: " + std::to_string((int)score) + " / " + std::to_string(WIN_SCORE));
            highScoreText.setString("Record: " + std::to_string((int)highScore));
            window.draw(scoreText);
            window.draw(highScoreText);

            const float heartSize = 45.f;
            const float heartSpacing = 55.f;
            const float heartStartX = GAME_WIDTH - (heartSpacing * 3) - 20.f;
            const float heartY = 20.f;

            for (int i = 0; i < 3; i++) {
                float x = heartStartX + (i * heartSpacing);
                sf::Color color = (i >= lives)
                    ? sf::Color(80, 80, 80)
                    : sf::Color(220, 40, 60);
                drawHeart(window, x, heartY, heartSize, color);
            }
        }
        else if (state == GameState::GameOver) {
            for (auto& o : obstacles) o.draw(window);
            player.draw(window);

            sf::RectangleShape overlay(sf::Vector2f(GAME_WIDTH, GAME_HEIGHT));
            overlay.setFillColor(sf::Color(0, 0, 0, 160));
            window.draw(overlay);

            window.draw(gameOverText);

            sf::Text s("Score: " + std::to_string((int)score), font, 28);
            s.setFillColor(sf::Color::White);
            centerTextAt(s, GAME_WIDTH/2.f, 270.f);
            window.draw(s);

            sf::Text hs("Meilleur score: " + std::to_string((int)highScore), font, 24);
            hs.setFillColor(sf::Color(255, 220, 120));
            centerTextAt(hs, GAME_WIDTH/2.f, 310.f);
            window.draw(hs);

            retryBtn.draw(window);
            menuBtn.draw(window);
        }
        else if (state == GameState::Victory) {
            // Dark overlay
            sf::RectangleShape overlay(sf::Vector2f(GAME_WIDTH, GAME_HEIGHT));
            overlay.setFillColor(sf::Color(20, 10, 40, 210));
            window.draw(overlay);

            // Decorative golden frame
            sf::RectangleShape frame(sf::Vector2f(GAME_WIDTH - 160.f, GAME_HEIGHT - 120.f));
            frame.setPosition(80.f, 60.f);
            frame.setFillColor(sf::Color(30, 20, 50, 220));
            frame.setOutlineColor(sf::Color(255, 220, 100));
            frame.setOutlineThickness(4);
            window.draw(frame);

            // Title
            sf::Text victoryTitle("FELICITATIONS !", font, 70);
            victoryTitle.setFillColor(sf::Color(255, 220, 100));
            victoryTitle.setOutlineColor(sf::Color::Black);
            victoryTitle.setOutlineThickness(5);
            centerTextAt(victoryTitle, GAME_WIDTH/2.f, 130.f);
            window.draw(victoryTitle);

            // Decorative line
            sf::RectangleShape line(sf::Vector2f(400.f, 3.f));
            line.setFillColor(sf::Color(255, 220, 100));
            line.setPosition(GAME_WIDTH/2.f - 200.f, 185.f);
            window.draw(line);

            // Subtitle
            sf::Text victorySub("Lila a trouve sa liberte !", font, 30);
            victorySub.setFillColor(sf::Color::White);
            victorySub.setOutlineColor(sf::Color::Black);
            victorySub.setOutlineThickness(3);
            centerTextAt(victorySub, GAME_WIDTH/2.f, 225.f);
            window.draw(victorySub);

            // Message lines separated (easier to position)
            sf::Text msg1("Grace a toi, elle a echappe a un destin", font, 22);
            msg1.setFillColor(sf::Color(255, 240, 200));
            msg1.setOutlineColor(sf::Color::Black);
            msg1.setOutlineThickness(2);
            centerTextAt(msg1, GAME_WIDTH/2.f, 310.f);
            window.draw(msg1);

            sf::Text msg2("qu'elle n'avait pas choisi.", font, 22);
            msg2.setFillColor(sf::Color(255, 240, 200));
            msg2.setOutlineColor(sf::Color::Black);
            msg2.setOutlineThickness(2);
            centerTextAt(msg2, GAME_WIDTH/2.f, 345.f);
            window.draw(msg2);

            sf::Text msg3("Certaines filles ne peuvent compter", font, 22);
            msg3.setFillColor(sf::Color(255, 240, 200));
            msg3.setOutlineColor(sf::Color::Black);
            msg3.setOutlineThickness(2);
            centerTextAt(msg3, GAME_WIDTH/2.f, 400.f);
            window.draw(msg3);

            sf::Text msg4("que sur elles-memes... et sur toi.", font, 22);
            msg4.setFillColor(sf::Color(255, 240, 200));
            msg4.setOutlineColor(sf::Color::Black);
            msg4.setOutlineThickness(2);
            centerTextAt(msg4, GAME_WIDTH/2.f, 435.f);
            window.draw(msg4);

            // Score
            sf::Text sc("Score final: " + std::to_string((int)score), font, 28);
            sc.setFillColor(sf::Color(255, 220, 100));
            sc.setOutlineColor(sf::Color::Black);
            sc.setOutlineThickness(3);
            centerTextAt(sc, GAME_WIDTH/2.f, 520.f);
            window.draw(sc);

            // Decorative hearts
            drawHeart(window, GAME_WIDTH/2.f - 250.f, 505.f, 35.f, sf::Color(220, 40, 60));
            drawHeart(window, GAME_WIDTH/2.f + 215.f, 505.f, 35.f, sf::Color(220, 40, 60));

            // Buttons (side by side, at bottom)
            victoryRetryBtn.draw(window);
            victoryMenuBtn.draw(window);
        }

        window.display();
    }

    return 0;
}