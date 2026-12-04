#version 410 core

in vec2 fTexCoords;

uniform sampler2D diffuseTexture;
uniform bool hasDiffuseTexture;

void main()
{
    if (hasDiffuseTexture && texture(diffuseTexture, fTexCoords).a < 0.5f) {
        discard;
    }
}
