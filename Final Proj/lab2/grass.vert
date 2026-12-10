#version 330 core

// Input
layout(location = 0) in vec3 vertexPosition_modelspace;
layout(location = 1) in vec2 vertexUV;

// Matrix for vertex transformation
uniform mat4 MVP;

//Output
out vec2 UV;

void main()
{
    // Transform vertex
    gl_Position = MVP * vec4(vertexPosition_modelspace, 1);
    // Pass UV to the fragment shader 
    UV = vertexUV;
}