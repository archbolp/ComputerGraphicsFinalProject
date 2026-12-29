#version 330 core
//gaussian
// Input
in vec2 uv;

uniform sampler2D sceneTexture; 
uniform int horizontal; //1 = left/ right

// Output
out vec3 finalColor;

void main() {
    float weight[5] = float[](70.0/256.0, 56.0/256.0, 28.0/256.0, 8.0/256.0, 1.0/256.0);//Pascals triangle
    vec2 pixelSize = 1.0/textureSize(sceneTexture, 0);
    vec2 direction = (horizontal == 1) ? vec2(pixelSize.x, 0.0) : vec2(0.0, pixelSize.y);
    vec3 sum = texture(sceneTexture, uv).rgb * weight[0]; //centre
    for (int i = 1; i < 5; i++) {
        sum += texture(sceneTexture, uv + direction * i).rgb * weight[i];
        sum += texture(sceneTexture, uv - direction * i).rgb * weight[i];
    }
    finalColor = sum;
}