cmake_minimum_required(VERSION 3.20)
project(BalloonShooting LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

include(FetchContent)
FetchContent_Declare(glm
  GIT_REPOSITORY https://github.com/g-truc/glm.git
  GIT_TAG 1.0.1
  GIT_SHALLOW ON)
FetchContent_MakeAvailable(glm)

add_library(game STATIC src/game.cpp)
target_link_libraries(game PUBLIC glm::glm)
if(MSVC)
  target_compile_options(game PUBLIC /W4)
else()
  target_compile_options(game PUBLIC -Wall -Wextra)
endif()

add_executable(balloon
  src/main.cpp
  src/renderer.cpp
  src/graphics/mesh.cpp
  src/graphics/shader.cpp
  src/graphics/texture.cpp)
target_link_libraries(balloon PRIVATE game)
target_include_directories(balloon SYSTEM PRIVATE third_party/stb)

if(EMSCRIPTEN)
  target_compile_options(game PUBLIC -fexceptions)
  target_link_options(balloon PRIVATE
    -fexceptions
    -sUSE_GLFW=3
    -sMIN_WEBGL_VERSION=2
    -sMAX_WEBGL_VERSION=2
    -sALLOW_MEMORY_GROWTH=1
    -sENVIRONMENT=web
    "SHELL:--shell-file ${CMAKE_SOURCE_DIR}/web/shell.html"
    "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/assets@assets"
    "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/shaders@shaders")
  set_target_properties(balloon PROPERTIES
    OUTPUT_NAME index
    SUFFIX .html
    LINK_DEPENDS ${CMAKE_SOURCE_DIR}/web/shell.html)
else()
  set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
    GIT_SHALLOW ON)
  FetchContent_MakeAvailable(glfw)

  add_library(glad STATIC third_party/glad/glad.c)
  target_include_directories(glad SYSTEM PUBLIC third_party/glad/include)
  target_link_libraries(glad PUBLIC ${CMAKE_DL_LIBS})
  target_link_libraries(balloon PRIVATE glad glfw)

  # The game reads its images and shaders from the folder it runs in.
  add_custom_command(TARGET balloon POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:balloon>/assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:balloon>/shaders)

  enable_testing()
  add_executable(game_test tests/game_test.cpp)
  target_link_libraries(game_test PRIVATE game)
  add_test(NAME game_rules COMMAND game_test)
endif()
