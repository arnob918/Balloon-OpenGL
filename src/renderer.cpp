#include "renderer.h"

#include <string>

#include "graphics/gl.h"

namespace {

const std::array<glm::vec3, 4> kLamps = {
    glm::vec3(1.5f, 5.5f, 0.0f), glm::vec3(1.5f, 7.6f, 10.0f),
    glm::vec3(-1.5f, 5.5f, 0.0f), glm::vec3(-1.5f, 7.6f, 10.0f)};

glm::mat4 place(glm::vec3 position, glm::vec3 size) {
    return glm::scale(glm::translate(glm::mat4(1.0f), position), size);
}

} // namespace

Renderer::Renderer()
    : lit_("shaders/lit.vert", {"shaders/lighting.glsl", "shaders/lit.frag"}),
      picture_("shaders/picture.vert", {"shaders/picture.frag"}),
      white_("assets/white.png"), wall_("assets/wall.png"), floor_("assets/floor.png"),
      table_("assets/table.png"), start_("assets/start.png"), gameOver_("assets/game_over.png") {
    for (int i = 0; i < 10; i++) {
        digits_[i] = std::make_unique<Texture>("assets/digit-" + std::to_string(i) + ".png");
    }
}

void Renderer::draw(const Game& game, const Camera& camera, const Lights& lights, int width, int height) {
    float aspect = static_cast<float>(width) / static_cast<float>(height);
    glViewport(0, 0, width, height);
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.05f, 0.05f, 0.07f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (game.screen() != Screen::Playing) {
        drawScreen(game, aspect);
        return;
    }

    for (const Shader* shader : {&lit_, &picture_}) {
        shader->set("projection", camera.projection(aspect));
        shader->set("view", camera.view());
    }
    lit_.set("viewPos", camera.position());
    setLights(lights);

    drawRoom(lights);
    drawGun(game);
    for (const Balloon& balloon : game.balloons()) {
        drawColored(balloon_, place(balloon.position, {0.8f, 1.0f, 0.8f}), {1.0f, 0.05f, 0.05f});
    }
    if (game.bullet()) {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), game.bullet()->position);
        drawColored(balloon_, glm::scale(model, glm::vec3(0.14f)), {1.0f, 0.8f, 0.2f});
    }

    // Score on the left of the back wall, time on the right.
    drawNumber(game.score(), 3, {3.6f, 5.6f, 11.9f}, {0.9f, 1.4f}, 0.95f);
    drawNumber(game.secondsLeft(), 2, {-2.4f, 5.6f, 11.9f}, {0.9f, 1.4f}, 0.95f);
}

void Renderer::setLights(const Lights& lights) {
    glm::vec3 parts(lights.ambient, lights.diffuse, lights.specular);
    lit_.set("parts", parts);
    lit_.set("directionalOn", static_cast<int>(lights.directional));
    lit_.set("pointOn", static_cast<int>(lights.point));
    lit_.set("spotOn", static_cast<int>(lights.spot));
    for (std::size_t i = 0; i < kLamps.size(); i++) {
        lit_.set("lamps[" + std::to_string(i) + "]", kLamps[i]);
    }
}

void Renderer::drawColored(const Mesh& mesh, const glm::mat4& model, glm::vec3 color) {
    lit_.set("model", model);
    lit_.set("color", color);
    lit_.set("repeat", glm::vec2(1.0f));
    white_.bind();
    mesh.draw();
}

void Renderer::drawBox(const Texture& texture, glm::vec3 corner, glm::vec3 size, glm::vec2 repeat) {
    lit_.set("model", place(corner, size));
    lit_.set("color", glm::vec3(1.0f));
    lit_.set("repeat", repeat);
    texture.bind();
    cube_.draw();
}

void Renderer::drawPicture(const Texture& texture, glm::vec3 corner, glm::vec2 size) {
    picture_.set("model", place(corner, glm::vec3(size, 0.01f)));
    texture.bind();
    cube_.draw();
}

void Renderer::drawNumber(int value, int digits, glm::vec3 leftCorner, glm::vec2 digitSize, float step) {
    // Rightmost digit first. Moving right on the screen means smaller x.
    for (int i = digits - 1; i >= 0; i--, value /= 10) {
        glm::vec3 corner = leftCorner - glm::vec3(i * step + digitSize.x, 0, 0);
        drawPicture(*digits_[value % 10], corner, digitSize);
    }
}

void Renderer::drawRoom(const Lights& lights) {
    drawBox(floor_, {-5.5f, -0.1f, -8.0f}, {10.0f, 0.1f, 20.0f}, {5.0f, 10.0f});
    drawBox(wall_, {4.3f, -0.1f, -8.0f}, {0.2f, 10.0f, 20.0f}, {5.0f, 2.5f});
    drawBox(wall_, {-5.5f, -0.1f, -8.0f}, {0.2f, 10.0f, 20.0f}, {5.0f, 2.5f});
    drawBox(wall_, {-5.5f, -0.1f, 12.0f}, {10.0f, 10.0f, 0.2f}, {2.5f, 2.5f});
    drawBox(table_, {-5.5f, -0.2f, -8.0f}, {10.0f, 1.0f, 1.0f}, {2.0f, 1.0f});
    drawColored(bullet_, place({-1.1f, 0.72f, -7.6f}, glm::vec3(0.2f)), {0.9f, 0.6f, 0.15f});

    for (glm::vec3 lamp : kLamps) {
        picture_.set("tint", glm::vec3(lights.point ? 0.9f : 0.15f));
        drawPicture(white_, lamp - glm::vec3(0.1f), glm::vec2(0.2f));
    }
    picture_.set("tint", glm::vec3(1.0f));
}

void Renderer::drawGun(const Game& game) {
    // The gun points along +z before it is turned.
    glm::mat4 gun = glm::translate(glm::mat4(1.0f), Game::kGunPosition);
    gun = glm::rotate(gun, glm::radians(game.yaw()), {0, 1, 0});
    gun = glm::rotate(gun, glm::radians(-game.pitch()), {1, 0, 0});

    for (float side : {-0.03f, 0.03f}) {
        drawColored(cylinder_, gun * place({side, 0, 0}, {0.03f, 0.03f, Game::kBarrelLength}), {0.75f, 0.75f, 0.8f});
    }
    drawColored(cube_, gun * place({-0.055f, -0.08f, 0.0f}, {0.11f, 0.08f, 0.4f}), {0.55f, 0.08f, 0.05f});
    drawColored(cube_, gun * place({-0.05f, -0.12f, -0.35f}, {0.1f, 0.14f, 0.4f}), {0.35f, 0.2f, 0.1f});
}

void Renderer::drawScreen(const Game& game, float aspect) {
    // A flat 4:3 picture in the middle of the window. As in the room, +x is on the
    // left and smaller z is closer.
    float height = aspect < 4.0f / 3.0f ? aspect * 3.0f / 4.0f : 1.0f;
    picture_.set("projection", glm::ortho(aspect, -aspect, -1.0f, 1.0f, 2.0f, -2.0f));
    picture_.set("view", glm::scale(glm::mat4(1.0f), glm::vec3(height)));
    picture_.set("tint", glm::vec3(1.0f));
    glm::vec2 size(8.0f / 3.0f, 2.0f);
    bool over = game.screen() == Screen::GameOver;
    drawPicture(over ? gameOver_ : start_, {-size.x / 2, -size.y / 2, 0}, size);
    if (over) drawNumber(game.score(), 3, {0.36f, -0.38f, -0.5f}, {0.22f, 0.34f}, 0.25f);
}
