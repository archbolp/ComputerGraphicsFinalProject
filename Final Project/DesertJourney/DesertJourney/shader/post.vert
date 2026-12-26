#version 330 core

// Input
layout(location = 0) in vec2 vertexPosition; // screen
layout(location = 2) in vec2 vertexUV;// tex

// Output
out vec2 uv;

void main() {
    gl_Position = vec4(vertexPosition, 0.0, 1.0);
    uv = vertexUV;
}