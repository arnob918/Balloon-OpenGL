#include "game.h"

#include <algorithm>
#include <cmath>

#include <glm/gtc/constants.hpp>

namespace {
// The game advances in small fixed steps, so it plays the same at any frame
// rate and a bullet can't jump over a balloon between two frames.
constexpr float kStep = 1.0f / 240.0f;
constexpr float kLongestFrame = 0.1f; // for example after switching tabs
constexpr float kHitRadius = 0.6f;
} // namespace

Game::Game(unsigned int seed) : random_(seed) {
    for (Balloon& balloon : balloons_) respawn(balloon);
}

void Game::startRound() {
    if (screen_ == Screen::Playing) return;
    screen_ = Screen::Playing;
    score_ = 0;
    timeLeft_ = kRoundSeconds;
    pending_ = 0.0f;
    bullet_.reset();
    for (Balloon& balloon : balloons_) respawn(balloon);
}

void Game::fire() {
    if (screen_ != Screen::Playing || bullet_) return;
    glm::vec3 direction = gunDirection();
    bullet_ = Bullet{kGunPosition + direction * kBarrelLength, direction};
}

void Game::turnGun(float yaw, float pitch) {
    yaw_ = std::clamp(yaw_ + yaw, -kMaxAngle, kMaxAngle);
    pitch_ = std::clamp(pitch_ + pitch, -kMaxAngle, kMaxAngle);
}

void Game::aimAt(glm::vec3 target) {
    glm::vec3 to = target - kGunPosition;
    float yaw = glm::degrees(std::atan2(to.x, to.z));
    float pitch = glm::degrees(std::atan2(to.y, std::hypot(to.x, to.z)));
    turnGun(yaw - yaw_, pitch - pitch_);
}

glm::vec3 Game::gunDirection() const {
    float yaw = glm::radians(yaw_), pitch = glm::radians(pitch_);
    return {std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)};
}

int Game::secondsLeft() const {
    return static_cast<int>(std::ceil(timeLeft_));
}

void Game::update(float seconds) {
    if (screen_ != Screen::Playing) return;
    pending_ += std::clamp(seconds, 0.0f, kLongestFrame);
    while (pending_ >= kStep && screen_ == Screen::Playing) {
        step(kStep);
        pending_ -= kStep;
    }
}

void Game::step(float seconds) {
    timeLeft_ -= seconds;
    if (timeLeft_ <= 0.0f) {
        timeLeft_ = 0.0f;
        bullet_.reset();
        screen_ = Screen::GameOver;
        return;
    }

    for (Balloon& balloon : balloons_) {
        balloon.position.y += balloon.speed * seconds;
        if (balloon.position.y >= kCeiling) respawn(balloon);
    }

    if (!bullet_) return;
    bullet_->position += bullet_->direction * (kBulletSpeed * seconds);
    for (Balloon& balloon : balloons_) {
        if (!hits(bullet_->position, balloon.position)) continue;
        score_ += kPointsPerBalloon;
        respawn(balloon);
        bullet_.reset();
        return;
    }
    glm::vec3 at = bullet_->position;
    if (at.z > kBackWall || at.y < kFloor || at.y > 10.0f || std::abs(at.x) > 5.5f) bullet_.reset();
}

bool Game::hits(glm::vec3 bullet, glm::vec3 balloon) {
    glm::vec3 offset = bullet - balloon;
    if (offset.y >= 0.0f) return glm::length(offset) <= kHitRadius;
    return std::hypot(offset.x, offset.z) <= kHitRadius + offset.y;
}

void Game::respawn(Balloon& balloon) {
    auto pick = [this](float low, float high) {
        return std::uniform_real_distribution<float>(low, high)(random_);
    };
    balloon.position = {pick(-4.0f, 4.0f), kFloor, pick(4.0f, 6.0f)};
    balloon.speed = pick(0.8f, 2.4f);
}
