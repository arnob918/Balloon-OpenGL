// Tests for the game rules. No window or graphics card needed.
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "../src/game.h"
#include "../src/graphics/camera.h"

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); \
            std::exit(1);                                                    \
        }                                                                    \
    } while (0)

// Seconds until the round ends when the game runs at this frame rate.
float roundLength(float framesPerSecond) {
    Game game(1);
    game.startRound();
    int frames = 0;
    while (game.screen() == Screen::Playing) {
        game.update(1.0f / framesPerSecond);
        frames++;
    }
    return frames / framesPerSecond;
}

// Aims ahead of the balloon, so the bullet and the balloon meet.
void aimAhead(Game& game, const Balloon& balloon) {
    glm::vec3 target = balloon.position;
    for (int i = 0; i < 5; i++) {
        float flight = (glm::length(target - Game::kGunPosition) - Game::kBarrelLength) / Game::kBulletSpeed;
        target = balloon.position + glm::vec3(0, balloon.speed * flight, 0);
    }
    game.aimAt(target);
}

int main() {
    // A round lasts ten seconds at any frame rate.
    for (float fps : {15.0f, 30.0f, 60.0f, 144.0f, 1000.0f}) CHECK(std::abs(roundLength(fps) - 10.0f) < 0.1f);

    // Nothing happens before the round starts.
    {
        Game game(1);
        CHECK(game.screen() == Screen::Start);
        game.fire();
        game.update(0.05f);
        CHECK(!game.bullet() && game.score() == 0 && game.screen() == Screen::Start);
    }

    // The hit area is round on top and gets narrower towards the bottom.
    CHECK(Game::hits({0, 0.55f, 0}, {0, 0, 0}));
    CHECK(!Game::hits({0, 0.65f, 0}, {0, 0, 0}));
    CHECK(Game::hits({0.55f, 0, 0}, {0, 0, 0}));
    CHECK(Game::hits({0.1f, -0.4f, 0}, {0, 0, 0}));
    CHECK(!Game::hits({0.4f, -0.4f, 0}, {0, 0, 0}));

    // Well-aimed shots always score, even at a low frame rate.
    for (float fps : {15.0f, 60.0f, 144.0f}) {
        for (unsigned int seed = 0; seed < 300; seed++) {
            Game game(seed);
            game.startRound();
            game.update(0.05f);
            aimAhead(game, game.balloons()[0]);
            game.fire();
            CHECK(game.bullet());
            for (int i = 0; i < 100 && game.bullet(); i++) game.update(1.0f / fps);
            CHECK(game.score() == Game::kPointsPerBalloon);
        }
    }

    // Pointing the mouse at a balloon and clicking hits it, wherever it is.
    for (unsigned int seed = 0; seed < 300; seed++) {
        const float aspect = 4.0f / 3.0f;
        Camera camera;
        Game game(seed);
        game.startRound();
        for (int i = 0; i < 60 + static_cast<int>(seed % 60); i++) game.update(1.0f / 60.0f);
        glm::vec3 balloon = game.balloons()[0].position;
        glm::vec4 onScreen = camera.projection(aspect) * camera.view() * glm::vec4(balloon, 1.0f);
        glm::vec2 cursor(onScreen.x / onScreen.w, onScreen.y / onScreen.w);
        CHECK(std::abs(cursor.x) < 1 && std::abs(cursor.y) < 1);
        game.aimAt(camera.pointUnderCursor(cursor, aspect, 5.0f));
        game.fire();
        for (int i = 0; i < 60 && game.bullet(); i++) game.update(1.0f / 60.0f);
        CHECK(game.score() == Game::kPointsPerBalloon);
    }

    // A miss scores nothing, and the gun can fire again afterwards.
    {
        Game game(3);
        game.startRound();
        game.turnGun(0, 60);
        game.fire();
        for (int i = 0; i < 60; i++) game.update(1.0f / 60.0f);
        CHECK(game.score() == 0 && !game.bullet());
        game.fire();
        CHECK(game.bullet());
    }

    // Balloons stay inside the room, and the gun can't turn too far.
    {
        Game game(4);
        game.startRound();
        while (game.screen() == Screen::Playing) {
            game.update(1.0f / 60.0f);
            for (const Balloon& b : game.balloons()) {
                CHECK(b.position.y >= Game::kFloor && b.position.y < Game::kCeiling + 0.1f);
                CHECK(std::abs(b.position.x) <= 4.0f);
            }
        }
        game.turnGun(500, -500);
        CHECK(game.yaw() == Game::kMaxAngle && game.pitch() == -Game::kMaxAngle);
    }

    // A new round starts from zero.
    {
        Game game(5);
        game.startRound();
        game.update(0.05f);
        aimAhead(game, game.balloons()[0]);
        game.fire();
        while (game.screen() == Screen::Playing) game.update(1.0f / 60.0f);
        CHECK(game.screen() == Screen::GameOver && game.score() >= 5 && game.secondsLeft() == 0);
        game.startRound();
        CHECK(game.score() == 0 && game.secondsLeft() == 10);
    }
    std::puts("All game tests passed.");
}
