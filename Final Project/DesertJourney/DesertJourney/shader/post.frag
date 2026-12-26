#version 330 core

// Input
in vec2 uv;

uniform sampler2D sceneTexture;//drawn off screen
uniform sampler2D bloomTexture;// blur
uniform sampler2D ambientTexture;
uniform sampler2D occlusionTexture;// 1 = open, 0 = enclosed
uniform float bloomStrength;
uniform float occlusionStrength;
uniform int showOcclusion;

// Output
out vec3 finalColor;

void main() {
    float occlusion = texture(occlusionTexture, uv).r;
    if (showOcclusion == 1) { finalColor = vec3(occlusion); return; }
    vec3 rad = texture(sceneTexture, uv).rgb; // light (>1 = bloom)
    vec3 ambient = texture(ambientTexture, uv).rgb;
    rad -= ambient * (1.0 - occlusion) * occlusionStrength; //remove ambient
    rad = max(rad, vec3(0.0));
    rad += bloomStrength * texture(bloomTexture, uv).rgb;   // add glow (bloom)
    // tone mapping + gamma correction (Lab 3)
    vec3 tone_mapping = rad/(1 + rad); // tone mapping (Lab 3)
    float gamma = 2.2; //gamma correction (Lab 3)
    finalColor = pow(tone_mapping, vec3(1/gamma));
}