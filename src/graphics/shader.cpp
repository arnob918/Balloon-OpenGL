#include "shader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

#include <glm/gtc/type_ptr.hpp>

#include "gl.h"

namespace {

// The shader files have no #version line, because desktop and web need different ones.
#ifdef __EMSCRIPTEN__
const char* kHeader = "#version 300 es\nprecision highp float;\n";
#else
const char* kHeader = "#version 330 core\n";
#endif

std::string readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Can't open shader " + path);
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

unsigned int compile(GLenum type, const std::string& source, const std::string& name) {
    unsigned int shader = glCreateShader(type);
    const char* text = source.c_str();
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    int ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024] = "";
        glGetShaderInfoLog(shader, sizeof log, nullptr, log);
        throw std::runtime_error("Can't compile " + name + ":\n" + log);
    }
    return shader;
}

} // namespace

Shader::Shader(const std::string& vertexFile, const std::vector<std::string>& fragmentFiles) {
    std::string fragmentSource = kHeader;
    for (const std::string& file : fragmentFiles) fragmentSource += readFile(file) + "\n";
    unsigned int vertex = compile(GL_VERTEX_SHADER, kHeader + readFile(vertexFile), vertexFile);
    unsigned int fragment = compile(GL_FRAGMENT_SHADER, fragmentSource, fragmentFiles.back());

    program_ = glCreateProgram();
    glAttachShader(program_, vertex);
    glAttachShader(program_, fragment);
    glLinkProgram(program_);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    int ok = 0;
    glGetProgramiv(program_, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024] = "";
        glGetProgramInfoLog(program_, sizeof log, nullptr, log);
        throw std::runtime_error("Can't link " + vertexFile + ":\n" + log);
    }
}

Shader::~Shader() { glDeleteProgram(program_); }

void Shader::use() const { glUseProgram(program_); }

int Shader::location(const std::string& name) const {
    use();
    return glGetUniformLocation(program_, name.c_str());
}

void Shader::set(const std::string& name, int value) const { glUniform1i(location(name), value); }
void Shader::set(const std::string& name, float value) const { glUniform1f(location(name), value); }
void Shader::set(const std::string& name, const glm::vec2& value) const {
    glUniform2fv(location(name), 1, glm::value_ptr(value));
}
void Shader::set(const std::string& name, const glm::vec3& value) const {
    glUniform3fv(location(name), 1, glm::value_ptr(value));
}
void Shader::set(const std::string& name, const glm::mat4& value) const {
    glUniformMatrix4fv(location(name), 1, GL_FALSE, glm::value_ptr(value));
}
