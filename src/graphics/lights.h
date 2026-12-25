// Which lights are on, and which parts of the lighting are shown.
// Based on the light classes by Nazirul Hasan.
#pragma once

struct Lights {
    bool directional = false;
    bool point = true;
    bool spot = false;
    bool ambient = true;
    bool diffuse = true;
    bool specular = true;
};
