// OpenGL 3.3 on desktop, WebGL 2 (OpenGL ES 3) in the browser.
#pragma once

#ifdef __EMSCRIPTEN__
#include <GLES3/gl3.h>
#else
#include <glad/glad.h>
#endif
