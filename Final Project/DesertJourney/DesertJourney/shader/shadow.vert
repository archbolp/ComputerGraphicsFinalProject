#version 330 core

//Input
layout(location = 0) in vec3 vertexPosition;


uniform mat4 model;
uniform mat4 lightSpaceMatrix;

void main()
{
    gl_Position = lightSpaceMatrix * model * vec4(vertexPosition, 1);
}