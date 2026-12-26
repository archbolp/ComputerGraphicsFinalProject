#version 330 core

// Input
in vec2 uv;

uniform sampler2D sceneTexture;//drawn off screen
uniform sampler2D bloomTexture;// blur
uniform float bloomStrength;


// Output
out vec3 finalColor;

void main() {
    vec3 rad = texture(sceneTexture, uv).rgb; // light (>1 = bloom)
    rad += bloomStrength * texture(bloomTexture, uv).rgb; 
    // tone mapping + gamma correction (Lab 3)
    vec3 tone_mapping = rad/(1 + rad); // tone mapping (Lab 3)
    float gamma = 2.2; //gamma correction (Lab 3)
    finalColor = pow(tone_mapping, vec3(1/gamma));
}