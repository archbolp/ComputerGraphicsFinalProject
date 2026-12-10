#version 330 core
//Input
layout(location = 0) in vec3 vertexPosition;
layout(location = 2) in vec2 vertexUV;

//Matrix for vertex transformation
uniform mat4 MVP;

//Output
out vec2 uv;

void main()
{
    // Transform vertex
    gl_Position = MVP * vec4(vertexPosition, 1.0);
    // Pass UV to the fragment shader 
    uv = vertexUV;
}