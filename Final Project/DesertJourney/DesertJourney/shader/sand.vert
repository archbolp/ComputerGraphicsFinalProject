#version 330 core

//Input
layout(location = 0) in vec3 vertexPosition;

uniform mat4 MVP;
uniform float uvScale;
uniform mat4 lightSpaceMatrix;

//Output
out vec2 uv;
out vec4 fragPosLightSpace;

void main()
{
    gl_Position = MVP * vec4(vertexPosition, 1.0);
    uv = vertexPosition.xz * uvScale;
    fragPosLightSpace = lightSpaceMatrix * vec4(vertexPosition, 1); // sand is already in world space, no model

}