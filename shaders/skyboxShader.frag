#version 410 core

in vec3 textureCoordinates;
out vec4 color;

uniform samplerCube skybox;
uniform vec3 fogColor;
uniform bool daytime;

void main()
{
    vec3 dir = normalize(textureCoordinates);
    vec3 sky = texture(skybox, textureCoordinates).rgb;
    float fogFactor = smoothstep(0.0, 0.35, dir.y);
    vec3 sceneFogColor = daytime ? fogColor : vec3(0.015f, 0.02f, 0.035f);
    if (!daytime) sky *= 0.12f;
    color = vec4(mix(sceneFogColor, sky, fogFactor), 1.0);
}