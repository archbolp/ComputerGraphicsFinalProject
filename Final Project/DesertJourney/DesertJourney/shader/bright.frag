#version 330 core
//only keep pixels above thresh
// Input
in vec2 uv;

uniform sampler2D sceneTexture; //HDR
uniform float threshold;

// Output
out vec3 finalColor;

void main() {
    vec3 rad = texture(sceneTexture, uv).rgb;
    float brightness = max(rad.r, max(rad.g, rad.b)); //brightest 
    float amount = max(brightness - threshold, 0.0)/max(brightness, 0.0001);
    finalColor = rad * amount; //only bright stuff
}