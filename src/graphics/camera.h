// The player's view. The camera looks along +z, so +x is on the left of the screen.
#pragma once

#include <algorithm>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera {
public:
    // Moves in the player's own directions, staying near the shooting table.
    void move(float right, float forward) {
        position_.x = std::clamp(position_.x - right, -3.0f, 3.0f);
        position_.z = std::clamp(position_.z + forward, -12.0f, -9.0f);
    }
    glm::vec3 position() const { return position_; }
    glm::mat4 view() const { return glm::lookAt(position_, position_ + glm::vec3(0, 0, 1), glm::vec3(0, 1, 0)); }
    glm::mat4 projection(float aspect) const {
        return glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);
    }
    // The point under the cursor at depth z. x and y go from -1 to 1, with y up.
    glm::vec3 pointUnderCursor(glm::vec2 cursor, float aspect, float z) const {
        glm::vec4 far = glm::inverse(projection(aspect) * view()) * glm::vec4(cursor, 1.0f, 1.0f);
        glm::vec3 direction = glm::vec3(far) / far.w - position_;
        return position_ + direction * ((z - position_.z) / direction.z);
    }

private:
    glm::vec3 position_{0.0f, 2.0f, -11.0f};
};
