#version 330 core

// Input
layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexNormal;
layout(location = 2) in vec2 vertexUV;

// Matrix for vertex transformation
uniform mat4 MVP;
uniform mat3 normalMatrix; //turns nirmals into buildings, handles non uniformity 
uniform mat4 model;
uniform mat4 lightSpaceMatrix;

// Output 
// TODO: To add UV to this vertex shader 
out vec2 uv;
out vec3 worldNormal;
out vec3 worldPosition;
out vec4 fragPosLightSpace;

void main() {
    // Transform vertex
    gl_Position =  MVP * vec4(vertexPosition, 1);
    // TODO: Pass UV to the fragment shader  
    uv = vertexUV; 
    worldNormal = normalMatrix * vertexNormal;
    worldPosition = vec3(model * vec4(vertexPosition, 1));
	fragPosLightSpace = lightSpaceMatrix * model * vec4(vertexPosition, 1);
}
