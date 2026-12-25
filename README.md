# Balloon Shooting

[![Build](https://github.com/arnob918/Balloon-OpenGL/actions/workflows/build.yml/badge.svg)](https://github.com/arnob918/Balloon-OpenGL/actions/workflows/build.yml)

A small 3D shooting game in C++17 and OpenGL. Pop as many balloons as you can in
10 seconds. The same code runs on Windows, Linux and in the browser.

### ▶ [Play it in your browser](https://arnob918.github.io/Balloon-OpenGL/)

You need a computer with a mouse or keyboard.

![The shooting room, with two balloons, the gun, the score and the time left](docs/playing.png)

## Controls

| Input | Action |
|---|---|
| Mouse, or arrow keys | Aim |
| Click, <kbd>G</kbd> or <kbd>Space</kbd> | Shoot |
| Click or <kbd>R</kbd> | Start a round |
| <kbd>W</kbd> <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd> | Move |
| <kbd>1</kbd> <kbd>2</kbd> <kbd>3</kbd> | Switch the directional light, lamps and spotlight |
| <kbd>4</kbd> <kbd>5</kbd> <kbd>6</kbd> | Switch ambient, diffuse and specular lighting |

## How it works

- **Same speed everywhere.** The rules run in fixed steps of 1/240 second, however
  fast the screen refreshes. Small steps also stop a bullet from jumping over a
  balloon between two frames.
- **Hit detection.** A balloon is half a sphere on top of a cone, and the hit area
  has the same shape.
- **Aiming.** The mouse position is turned into a ray from the camera into the room.
  The gun then points to where the ray reaches the balloons.
- **Lighting.** Phong shading per pixel, with four lamps that fade with distance, a
  directional light and a spotlight with a soft edge.
- **Shapes.** Every shape is built in code. The bullet is a Bezier curve turned
  around an axis.
- **In the browser.** [Emscripten](https://emscripten.org) compiles the C++ to
  WebAssembly, and OpenGL calls become WebGL 2.

![The room with the lamps off and the spotlight on](docs/spotlight.png)

## Code

| Path | What it does |
|---|---|
| [`src/game.cpp`](src/game.cpp) | The rules: balloons, bullets, score and time. No graphics, so it can be tested alone |
| [`src/renderer.cpp`](src/renderer.cpp) | Draws the room, gun, balloons and screens |
| [`src/main.cpp`](src/main.cpp) | Window, mouse and keyboard |
| [`src/graphics/`](src/graphics) | Shaders, shapes, images and camera |
| [`shaders/`](shaders) | GLSL shared by desktop and web |
| [`tests/game_test.cpp`](tests/game_test.cpp) | Tests for the rules and for aiming |
| [`tools/make_assets.py`](tools/make_assets.py) | Draws all the images the game uses |

## Build it

You need CMake 3.20 or newer and a C++17 compiler. CMake downloads GLFW and GLM.

```bash
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release
```

The game is `build/balloon`, or `build\Release\balloon.exe` with Visual Studio. Run
it from its own folder, because it reads the `assets` and `shaders` folders next to it.

On Ubuntu, install the window system headers first:

```bash
sudo apt install xorg-dev libwayland-dev libxkbcommon-dev libgl1-mesa-dev
```

For the browser version, [install Emscripten](https://emscripten.org/docs/getting_started/downloads.html), then:

```bash
emcmake cmake -S . -B build-web
cmake --build build-web
emrun build-web/index.html
```

## Credits

I made the first version in 2023 for a computer graphics course at KUET.

- **Nazirul Hasan:** the original base program, camera, cube, sphere and light classes.
- **Papon:** the original Bezier curve class.
- **[LearnOpenGL](https://learnopengl.com):** the shader class and lighting tutorials.
- **Libraries:** [GLFW](https://www.glfw.org), [GLM](https://github.com/g-truc/glm),
  [glad](https://github.com/Dav1dde/glad) and [stb_image](https://github.com/nothings/stb).
