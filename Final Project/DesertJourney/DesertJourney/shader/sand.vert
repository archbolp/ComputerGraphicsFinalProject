#version 330 core

//Input
layout(location = 0) in vec3 vertexPosition;

uniform mat4 MVP;
uniform float uvScale;

//Output
out vec2 uv;

void main()
{
    gl_Position = MVP * vec4(vertexPosition, 1.0);
    uv = vertexPosition.xz * uvScale;
}