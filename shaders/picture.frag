// Shows an image without lighting: screens, digits and lamps.
in vec2 TexCoords;

out vec4 FragColor;

uniform sampler2D image;
uniform vec3 tint;

void main()
{
    FragColor = vec4(tint * texture(image, TexCoords).rgb, 1.0);
}
