// A shape stored on the graphics card, and the shapes the game uses.
#pragma once

#include <vector>

#include <glm/glm.hpp>

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texture;
};

class Mesh {
public:
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
    ~Mesh();
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&&) = delete;

    void draw() const;

private:
    unsigned int vao_ = 0, vbo_ = 0, ebo_ = 0;
    int count_ = 0;
};

Mesh makeCube();     // from (0,0,0) to (1,1,1)
Mesh makeCylinder(); // radius 1, from z = 0 to z = 1
Mesh makeBalloon();  // radius 0.5: half a sphere on top of a cone
Mesh makeBullet();   // a Bezier curve turned around the y axis
