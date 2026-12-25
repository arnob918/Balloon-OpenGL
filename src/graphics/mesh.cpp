// The cube, sphere and cylinder are based on code by Nazirul Hasan, and the
// Bezier shape on code by Papon.
#include "mesh.h"

#include <cmath>
#include <cstddef>
#include <utility>

#include <glm/gtc/constants.hpp>

#include "gl.h"

namespace {

const float kTwoPi = glm::two_pi<float>();

// Joins rings of points, (sides + 1) per ring, into triangles.
std::vector<unsigned int> connectRings(int rings, int sides) {
    std::vector<unsigned int> indices;
    for (int ring = 0; ring + 1 < rings; ring++) {
        for (int side = 0; side < sides; side++) {
            unsigned int a = ring * (sides + 1) + side, b = a + sides + 1;
            indices.insert(indices.end(), {a, b, a + 1, a + 1, b, b + 1});
        }
    }
    return indices;
}

} // namespace

Mesh::Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices)
    : count_(static_cast<int>(indices.size())) {
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    auto attribute = [](unsigned int index, int size, std::size_t offset) {
        glVertexAttribPointer(index, size, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offset));
        glEnableVertexAttribArray(index);
    };
    attribute(0, 3, offsetof(Vertex, position));
    attribute(1, 3, offsetof(Vertex, normal));
    attribute(2, 2, offsetof(Vertex, texture));
    glBindVertexArray(0);
}

Mesh::Mesh(Mesh&& other) noexcept
    : vao_(std::exchange(other.vao_, 0)), vbo_(std::exchange(other.vbo_, 0)),
      ebo_(std::exchange(other.ebo_, 0)), count_(std::exchange(other.count_, 0)) {}

Mesh::~Mesh() {
    glDeleteVertexArrays(1, &vao_);
    glDeleteBuffers(1, &vbo_);
    glDeleteBuffers(1, &ebo_);
}

void Mesh::draw() const {
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, count_, GL_UNSIGNED_INT, nullptr);
}

Mesh makeCube() {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    auto face = [&](glm::vec3 corner, glm::vec3 right, glm::vec3 up, glm::vec3 normal) {
        unsigned int first = static_cast<unsigned int>(vertices.size());
        vertices.push_back({corner, normal, {0, 0}});
        vertices.push_back({corner + right, normal, {1, 0}});
        vertices.push_back({corner + right + up, normal, {1, 1}});
        vertices.push_back({corner + up, normal, {0, 1}});
        indices.insert(indices.end(), {first, first + 1, first + 2, first + 2, first + 3, first});
    };
    face({1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, 0, -1}); // front: the side the player sees
    face({0, 0, 1}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1});
    face({0, 0, 0}, {0, 0, 1}, {0, 1, 0}, {-1, 0, 0});
    face({1, 0, 1}, {0, 0, -1}, {0, 1, 0}, {1, 0, 0});
    face({1, 1, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 1, 0});
    face({0, 0, 0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0});
    return Mesh(vertices, indices);
}

Mesh makeCylinder() {
    const int sides = 24;
    std::vector<Vertex> vertices;
    for (int end = 0; end < 2; end++) {
        for (int side = 0; side <= sides; side++) {
            float angle = kTwoPi * side / sides;
            glm::vec3 out(std::cos(angle), std::sin(angle), 0.0f);
            vertices.push_back({out + glm::vec3(0, 0, end), out, {0, 0}});
        }
    }
    return Mesh(vertices, connectRings(2, sides));
}

Mesh makeBalloon() {
    const float radius = 0.5f;
    const int sides = 32, rings = 12; // rings for each half
    std::vector<Vertex> vertices;
    auto addRing = [&](float ringRadius, float y, float outward, float upward) {
        for (int side = 0; side <= sides; side++) {
            float angle = kTwoPi * side / sides;
            glm::vec3 out(std::sin(angle), 0.0f, std::cos(angle));
            vertices.push_back({out * ringRadius + glm::vec3(0, y, 0),
                                glm::normalize(out * outward + glm::vec3(0, upward, 0)), {0, 0}});
        }
    };
    for (int i = 0; i <= rings; i++) {
        float angle = glm::half_pi<float>() * (1.0f - static_cast<float>(i) / rings);
        addRing(radius * std::cos(angle), radius * std::sin(angle), std::cos(angle), std::sin(angle));
    }
    for (int i = 1; i <= rings; i++) {
        float down = static_cast<float>(i) / rings;
        addRing(radius * (1.0f - down), -radius * down, 1.0f, -down);
    }
    return Mesh(vertices, connectRings(2 * rings + 1, sides));
}

Mesh makeBullet() {
    // Distance from the axis and height, from the base to the tip.
    const std::vector<glm::dvec2> controlPoints = {
        {0.055, 0.325}, {0.155, 0.335}, {0.275, 0.340}, {0.430, 0.350}, {0.390, 0.440}, {0.305, 0.530},
        {0.290, 0.680}, {0.290, 0.830}, {0.290, 0.980}, {0.290, 1.125}, {0.290, 1.220}, {0.295, 1.355},
        {0.295, 1.485}, {0.275, 1.640}, {0.225, 1.805}, {0.160, 1.860}, {0.095, 1.955}, {0.040, 1.980}};
    const int steps = 40, sides = 20;

    // De Casteljau's algorithm: blend neighbouring points until one is left.
    auto curve = [&](double t) {
        std::vector<glm::dvec2> points = controlPoints;
        while (points.size() > 1) {
            for (std::size_t i = 0; i + 1 < points.size(); i++) points[i] = glm::mix(points[i], points[i + 1], t);
            points.pop_back();
        }
        return points[0];
    };

    std::vector<Vertex> vertices;
    for (int i = 0; i <= steps; i++) {
        glm::vec2 point(curve(static_cast<double>(i) / steps));
        for (int side = 0; side <= sides; side++) {
            float angle = kTwoPi * side / sides;
            glm::vec3 out(std::sin(angle), 0.0f, std::cos(angle));
            vertices.push_back({out * point.x + glm::vec3(0, point.y, 0), out, {0, 0}});
        }
    }
    return Mesh(vertices, connectRings(steps + 1, sides));
}
