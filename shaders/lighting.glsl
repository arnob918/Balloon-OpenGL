// Phong lighting, based on the course shaders and https://learnopengl.com
const int LAMPS = 4;

uniform vec3 viewPos;
uniform vec3 lamps[LAMPS];
uniform bool directionalOn;
uniform bool pointOn;
uniform bool spotOn;
uniform vec3 parts; // 1 or 0 for ambient, diffuse and specular

const vec3 SUN_DIRECTION = normalize(vec3(-0.4, -1.0, 0.6));
const vec3 SPOT_POSITION = vec3(-0.5, 9.0, -1.0);
const vec3 SPOT_DIRECTION = normalize(vec3(0.0, -0.75, 0.65));
const float SPOT_INNER = 0.94; // cosine of the angle where the edge starts to fade
const float SPOT_OUTER = 0.90;

// L points from the surface to the light.
vec3 phong(vec3 surface, vec3 N, vec3 V, vec3 L, vec3 strength)
{
    float diffuse = max(dot(N, L), 0.0);
    float specular = diffuse > 0.0 ? pow(max(dot(V, reflect(-L, N)), 0.0), 32.0) : 0.0;
    return surface * parts.x * strength.x
         + surface * parts.y * strength.y * diffuse
         + vec3(0.5) * parts.z * strength.z * specular;
}

vec3 lighting(vec3 surface, vec3 position, vec3 normal)
{
    vec3 N = normalize(normal);
    vec3 V = normalize(viewPos - position);
    vec3 result = vec3(0.0);

    if (pointOn) {
        for (int i = 0; i < LAMPS; i++) {
            vec3 toLamp = lamps[i] - position;
            float d = length(toLamp);
            float fade = 1.0 / (1.0 + 0.09 * d + 0.032 * d * d);
            result += fade * phong(surface, N, V, toLamp / d, vec3(0.25, 0.8, 1.0));
        }
    }
    if (directionalOn) {
        result += phong(surface, N, V, -SUN_DIRECTION, vec3(0.1, 0.5, 0.5));
    }
    if (spotOn) {
        vec3 L = normalize(SPOT_POSITION - position);
        float inside = smoothstep(SPOT_OUTER, SPOT_INNER, dot(-L, SPOT_DIRECTION));
        result += inside * phong(surface, N, V, L, vec3(0.1, 0.9, 1.0));
    }
    return result;
}
