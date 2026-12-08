#version 420 core

in vec3 ourColor;
in vec2 TexCoord;

uniform sampler2D ourTexture;

layout(location = 0) out vec4 FragColor;

void main()
{
    FragColor = texture(ourTexture, TexCoord);
}