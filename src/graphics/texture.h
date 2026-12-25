// An image on the graphics card. Throws std::runtime_error if it can't be loaded.
#pragma once

#include <string>

class Texture {
public:
    explicit Texture(const std::string& path);
    ~Texture();
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    void bind() const; // to texture unit 0

private:
    unsigned int id_ = 0;
};
