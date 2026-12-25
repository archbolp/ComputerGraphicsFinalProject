#version 330 core

// Input
layout(location = 0) in vec3 vertexPosition;
layout(location = 2) in vec2 vertexUV;
layout(location = 3) in vec4 joint;
layout(location = 4) in vec4 jointWeight;

// Output 
out vec2 uv;
out vec3 worldPosition;
out vec4 fragPosLightSpace;

uniform mat4 MVP;
uniform mat4 model;             // fox position, heading, scale
uniform mat4 lightSpaceMatrix;  //shadow lookup
uniform mat4 jointMatrices[25]; 

void main() {
    mat4 skinMat =
          jointWeight.x * jointMatrices[int(joint.x)]
        + jointWeight.y * jointMatrices[int(joint.y)]
        + jointWeight.z * jointMatrices[int(joint.z)] 
        + jointWeight.w * jointMatrices[int(joint.w)]; //skinning = sum(matrices)
    vec4 skinPos = skinMat * vec4(vertexPosition, 1.0); //skin matrix
    gl_Position =  MVP * skinPos; //transorm vertex
    uv = vertexUV;
    worldPosition = vec3(model * skinPos);
    fragPosLightSpace = lightSpaceMatrix * model * skinPos;
}