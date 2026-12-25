// Loads, compiles and links a shader program. Throws std::runtime_error on failure.
// Based on the Shader class from https://learnopengl.com
#pragma once

#include <string>
#include <vector>

#include <glm/glm.hpp>

class Shader {
public:
    // The fragment files are joined in order, so they can share functions.
    Shader(const std::string& vertexFile, const std::vector<std::string>& fragmentFiles);
    ~Shader();
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void use() const;
    // Each of these also makes the program current.
    void set(const std::string& name, int value) const;
    void set(const std::string& name, float value) const;
    void set(const std::string& name, const glm::vec2& value) const;
    void set(const std::string& name, const glm::vec3& value) const;
    void set(const std::string& name, const glm::mat4& value) const;

private:
    int location(const std::string& name) const;
    unsigned int program_ = 0;
};
