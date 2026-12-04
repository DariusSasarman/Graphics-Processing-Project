#version 410 core

in vec3 fPosition;
in vec3 fNormal;
in vec2 fTexCoords;
in vec4 fPosLightSpace;

out vec4 fColor;

//matrices
uniform mat4 model;
uniform mat4 view;
uniform mat3 normalMatrix;
//lighting
uniform vec3 lightDir;
uniform vec3 lightColor;
uniform bool daytime;
uniform sampler2D shadowMap;
// textures
uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform bool hasDiffuseTexture;
uniform bool hasSpecularTexture;
uniform bool twoSided;
uniform vec3 materialDiffuse;
uniform vec3 materialSpecular;
uniform vec3 materialEmission;
uniform float materialOpacity;
//fog
uniform float fogDensity;
uniform vec3 fogColor;
// lamp lights
uniform int numLamps;
uniform vec3 lampPos[16];
//components
vec3 ambient;
float ambientStrength = 0.2f;
vec3 diffuse;
vec3 specular;
float specularStrength = 0.5f;

float computeShadow(vec3 normalEye, vec3 lightDirN)
{
    vec3 projCoords = fPosLightSpace.xyz / fPosLightSpace.w;
    projCoords = projCoords * 0.5f + 0.5f;
    if (projCoords.z > 1.0f || projCoords.x < 0.0f || projCoords.x > 1.0f ||
        projCoords.y < 0.0f || projCoords.y > 1.0f) {
        return 0.0f;
    }

    float bias = max(0.003f * (1.0f - dot(normalize(normalEye), lightDirN)), 0.0005f);
    vec2 texelSize = 1.0f / vec2(textureSize(shadowMap, 0));
    float shadow = 0.0f;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float closestDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r;
            shadow += projCoords.z - bias > closestDepth ? 1.0f : 0.0f;
        }
    }
    return shadow / 9.0f;
}

void computeLampLights()
{
    vec4 fPosEye = view * model * vec4(fPosition, 1.0f);
    vec3 normalEye = normalize(normalMatrix * fNormal);
    if (twoSided && !gl_FrontFacing) normalEye = -normalEye;
    vec3 viewDir = normalize(-fPosEye.xyz);
    vec3 lampColor = 3.0f * vec3(1.0f, 0.75f, 0.4f);

    for (int i = 0; i < numLamps; i++) {
        vec3 lampEye = (view * vec4(lampPos[i], 1.0f)).xyz;
        vec3 L = normalize(lampEye - fPosEye.xyz);
        float dist = length(lampEye - fPosEye.xyz);
        float att = 1.0f / (1.0f + 0.014f * dist + 0.00007f * dist * dist);

        diffuse += att * max(dot(normalEye, L), 0.0f) * lampColor;

        vec3 H = normalize(L + viewDir);
        specular += att * specularStrength * pow(max(dot(normalEye, H), 0.0f), 32) * lampColor;
    }
}

float computeFog()
{
    vec4 fPosEye = view * model * vec4(fPosition, 1.0f);
    float fragDistance = length(fPosEye.xyz);
    float fogFactor = exp(-pow(fragDistance * fogDensity, 2.0f));
    return clamp(fogFactor, 0.0f, 1.0f);
}

void computeDirLight()
{
    vec4 fPosEye = view * model * vec4(fPosition, 1.0f);
    vec3 normalEye = normalize(normalMatrix * fNormal);
    if (twoSided && !gl_FrontFacing) normalEye = -normalEye;

    vec3 dir = daytime ? lightDir : -lightDir;
    vec3 lightCol = daytime ? lightColor : vec3(0.35f, 0.42f, 0.65f);

    vec3 lightDirN = vec3(normalize(view * vec4(dir, 0.0f)));

    vec3 viewDir = normalize(- fPosEye.xyz);

    ambient = ambientStrength * lightCol;

    float shadow = computeShadow(normalEye, lightDirN);
    diffuse = (1.0f - shadow) * max(dot(normalEye, lightDirN), 0.0f) * lightCol;

    vec3 reflectDir = reflect(-lightDirN, normalEye);
    float specCoeff = pow(max(dot(viewDir, reflectDir), 0.0f), 32);
    specular = (1.0f - shadow) * specularStrength * specCoeff * lightCol;
}

void main()
{
    vec4 texColor = hasDiffuseTexture ? texture(diffuseTexture, fTexCoords) : vec4(1.0f);
    if (hasDiffuseTexture && texColor.a < 0.5f) discard;

    vec3 specularTexColor = hasSpecularTexture ? texture(specularTexture, fTexCoords).rgb : vec3(1.0f);

    computeDirLight();
    if (!daytime) {
        ambient = vec3(0.08f, 0.09f, 0.13f);
    }
    computeLampLights();

    vec3 color = min((ambient + diffuse) * texColor.rgb * materialDiffuse
    + specular * specularTexColor * materialSpecular + materialEmission, 1.0f);
    color *= 0.9f;

    float fogFactor = computeFog();
    vec3 sceneFogColor = daytime ? fogColor : vec3(0.015f, 0.02f, 0.035f);
    fColor = vec4(mix(sceneFogColor, color, fogFactor), texColor.a * materialOpacity);
}