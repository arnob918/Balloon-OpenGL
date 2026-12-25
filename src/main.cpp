// Opens the window, reads the mouse and keyboard, and runs the game.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>

#include "graphics/gl.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "game.h"
#include "renderer.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
// Tells the page about the game, for the text under the canvas.
EM_JS(void, reportState, (int screen, int score, int secondsLeft), {
    if (Module.onGameState) Module.onGameState(screen, score, secondsLeft);
});
#else
void reportState(int, int, int) {}
#endif

namespace {

constexpr float kBalloonDepth = 5.0f;    // where the mouse aims
constexpr float kTurnSpeed = 40.0f;      // degrees per second, for the arrow keys
constexpr float kWalkSpeed = 2.5f;       // units per second
constexpr double kRestartDelay = 0.8;    // so a late shot doesn't skip the final score

struct App {
    explicit App(GLFWwindow* w) : window(w) {}
    GLFWwindow* window;
    Game game;
    Renderer renderer;
    Camera camera;
    Lights lights;
    double lastFrame = glfwGetTime();
    double roundEnded = -kRestartDelay;
};

App& appOf(GLFWwindow* window) { return *static_cast<App*>(glfwGetWindowUserPointer(window)); }

void startOrFire(App& app) {
    if (app.game.screen() == Screen::Playing) {
        app.game.fire();
    } else if (glfwGetTime() - app.roundEnded >= kRestartDelay) {
        app.game.startRound();
    }
}

void onKey(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) return;
    App& app = appOf(window);
    auto flip = [](bool& value) { value = !value; };
    switch (key) {
#ifndef __EMSCRIPTEN__
        case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window, GLFW_TRUE); break;
#endif
        case GLFW_KEY_R:
            if (app.game.screen() != Screen::Playing) startOrFire(app);
            break;
        case GLFW_KEY_1: flip(app.lights.directional); break;
        case GLFW_KEY_2: flip(app.lights.point); break;
        case GLFW_KEY_3: flip(app.lights.spot); break;
        case GLFW_KEY_4: flip(app.lights.ambient); break;
        case GLFW_KEY_5: flip(app.lights.diffuse); break;
        case GLFW_KEY_6: flip(app.lights.specular); break;
        default: break;
    }
}

void onMouseMove(GLFWwindow* window, double x, double y) {
    int width = 0, height = 0;
    glfwGetWindowSize(window, &width, &height);
    if (width <= 0 || height <= 0) return;
    App& app = appOf(window);
    glm::vec2 cursor(2.0 * x / width - 1.0, 1.0 - 2.0 * y / height);
    float aspect = static_cast<float>(width) / static_cast<float>(height);
    app.game.aimAt(app.camera.pointUnderCursor(cursor, aspect, kBalloonDepth));
}

void onMouseButton(GLFWwindow* window, int button, int action, int) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) startOrFire(appOf(window));
}

void readHeldKeys(App& app, float seconds) {
    auto held = [&](int key) { return glfwGetKey(app.window, key) == GLFW_PRESS ? 1.0f : 0.0f; };
    app.camera.move((held(GLFW_KEY_D) - held(GLFW_KEY_A)) * kWalkSpeed * seconds,
                    (held(GLFW_KEY_W) - held(GLFW_KEY_S)) * kWalkSpeed * seconds);
    app.game.turnGun((held(GLFW_KEY_LEFT) - held(GLFW_KEY_RIGHT)) * kTurnSpeed * seconds,
                     (held(GLFW_KEY_UP) - held(GLFW_KEY_DOWN)) * kTurnSpeed * seconds);
    if (held(GLFW_KEY_G) > 0 || held(GLFW_KEY_SPACE) > 0) app.game.fire();
}

void frame(App& app) {
    double now = glfwGetTime();
    float seconds = static_cast<float>(now - app.lastFrame);
    app.lastFrame = now;

    glfwPollEvents();
    readHeldKeys(app, seconds);
    bool wasPlaying = app.game.screen() == Screen::Playing;
    app.game.update(seconds);
    if (wasPlaying && app.game.screen() == Screen::GameOver) app.roundEnded = now;

    int width = 0, height = 0;
    glfwGetFramebufferSize(app.window, &width, &height);
    if (width > 0 && height > 0) app.renderer.draw(app.game, app.camera, app.lights, width, height);
    glfwSwapBuffers(app.window);
    reportState(static_cast<int>(app.game.screen()), app.game.score(), app.game.secondsLeft());
}

// "--smoke-test" plays a few frames and exits, to check that everything loads.
bool runSmokeTest(App& app) {
    app.game.startRound();
    for (int i = 0; i < 30; i++) frame(app);
    return glGetError() == GL_NO_ERROR && app.game.screen() == Screen::Playing;
}

} // namespace

int main(int argc, char** argv) {
    glfwSetErrorCallback([](int, const char* message) { std::fprintf(stderr, "GLFW: %s\n", message); });
    if (!glfwInit()) return EXIT_FAILURE;
#ifndef __EMSCRIPTEN__
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE); // needed on macOS
#endif
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(960, 720, "Balloon Shooting", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glfwMakeContextCurrent(window);
#ifndef __EMSCRIPTEN__
    glfwSwapInterval(1);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::fprintf(stderr, "Can't load OpenGL\n");
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glfwSetCursor(window, glfwCreateStandardCursor(GLFW_CROSSHAIR_CURSOR));
#endif

    int result = EXIT_SUCCESS;
    try {
#ifdef __EMSCRIPTEN__
        (void)argc, (void)argv, (void)runSmokeTest;
        static App app(window); // lives as long as the page
#else
        App app(window);
#endif
        glfwSetWindowUserPointer(window, &app);
        glfwSetKeyCallback(window, onKey);
        glfwSetCursorPosCallback(window, onMouseMove);
        glfwSetMouseButtonCallback(window, onMouseButton);

#ifdef __EMSCRIPTEN__
        // The browser calls this once per screen refresh.
        emscripten_set_main_loop_arg([](void* a) { frame(*static_cast<App*>(a)); }, &app, 0, false);
        return result;
#else
        if (argc > 1 && std::strcmp(argv[1], "--smoke-test") == 0) {
            result = runSmokeTest(app) ? EXIT_SUCCESS : EXIT_FAILURE;
        } else {
            while (!glfwWindowShouldClose(window)) frame(app);
        }
#endif
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        result = EXIT_FAILURE;
    }
    glfwTerminate();
    return result;
}
