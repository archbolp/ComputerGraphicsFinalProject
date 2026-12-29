#version 330 core

// averages pixels with 4x4 neighbours

// Input
in vec2 uv;

uniform sampler2D sceneTexture; //raw AO

// Output
out float occlusion;

void main() {
    vec2 pixelSize = 1.0/textureSize(sceneTexture, 0);
    float sum = 0.0;
    for (int x = -2; x < 2; x++) {
        for (int y = -2; y < 2; y++) {
            sum += texture(sceneTexture, uv + vec2(x, y) * pixelSize).r;
        }
    }
    occlusion = sum/16.0; //average
}