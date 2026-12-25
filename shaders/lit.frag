in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

out vec4 FragColor;

uniform sampler2D image;
uniform vec3 color;

void main()
{
    vec3 surface = color * texture(image, TexCoords).rgb;
    FragColor = vec4(lighting(surface, FragPos, Normal), 1.0);
}
