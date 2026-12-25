// The rules of the game. No graphics or input code, so it can be tested alone.
#pragma once

#include <array>
#include <optional>
#include <random>

#include <glm/glm.hpp>

enum class Screen { Start, Playing, GameOver };

struct Balloon {
    glm::vec3 position{0.0f};
    float speed = 0.0f; // units per second, upwards
};

struct Bullet {
    glm::vec3 position{0.0f};
    glm::vec3 direction{0.0f};
};

class Game {
public:
    static constexpr float kRoundSeconds = 10.0f;
    static constexpr int kPointsPerBalloon = 5;
    static constexpr float kBulletSpeed = 80.0f; // fast enough that nobody has to aim ahead
    static constexpr float kFloor = 0.0f;
    static constexpr float kCeiling = 6.0f; // balloons escape here
    static constexpr float kBackWall = 12.0f;
    static constexpr float kMaxAngle = 60.0f; // degrees, each way
    static constexpr glm::vec3 kGunPosition{0.0f, 1.0f, -7.0f};
    static constexpr float kBarrelLength = 0.8f;

    explicit Game(unsigned int seed = std::random_device{}());

    void startRound();            // does nothing while a round is running
    void fire();                  // one bullet at a time
    void turnGun(float yaw, float pitch); // degrees to add
    void aimAt(glm::vec3 target);
    void update(float seconds);

    Screen screen() const { return screen_; }
    int score() const { return score_; }
    int secondsLeft() const;
    float yaw() const { return yaw_; }
    float pitch() const { return pitch_; }
    glm::vec3 gunDirection() const;
    const std::array<Balloon, 2>& balloons() const { return balloons_; }
    const std::optional<Bullet>& bullet() const { return bullet_; }

    // The balloon is round on top and a cone below.
    static bool hits(glm::vec3 bullet, glm::vec3 balloon);

private:
    void step(float seconds);
    void respawn(Balloon& balloon);

    std::mt19937 random_;
    Screen screen_ = Screen::Start;
    std::array<Balloon, 2> balloons_;
    std::optional<Bullet> bullet_;
    int score_ = 0;
    float timeLeft_ = 0.0f;
    float pending_ = 0.0f; // time not simulated yet
    float yaw_ = 0.0f;     // degrees, positive towards +x
    float pitch_ = 0.0f;   // degrees, positive is up
};
