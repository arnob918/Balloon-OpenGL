// Draws the game. Needs an OpenGL context for its whole life.
#pragma once

#include <array>
#include <memory>

#include "game.h"
#include "graphics/camera.h"
#include "graphics/lights.h"
#include "graphics/mesh.h"
#include "graphics/shader.h"
#include "graphics/texture.h"

class Renderer {
public:
    Renderer();
    void draw(const Game& game, const Camera& camera, const Lights& lights, int width, int height);

private:
    void setLights(const Lights& lights);
    void drawColored(const Mesh& mesh, const glm::mat4& model, glm::vec3 color);
    void drawBox(const Texture& texture, glm::vec3 corner, glm::vec3 size, glm::vec2 repeat);
    void drawPicture(const Texture& texture, glm::vec3 corner, glm::vec2 size);
    void drawNumber(int value, int digits, glm::vec3 leftCorner, glm::vec2 digitSize, float step);
    void drawRoom(const Lights& lights);
    void drawGun(const Game& game);
    void drawScreen(const Game& game, float aspect);

    Shader lit_, picture_;
    Mesh cube_ = makeCube(), cylinder_ = makeCylinder(), balloon_ = makeBalloon(), bullet_ = makeBullet();
    Texture white_, wall_, floor_, table_, start_, gameOver_;
    std::array<std::unique_ptr<Texture>, 10> digits_;
};
