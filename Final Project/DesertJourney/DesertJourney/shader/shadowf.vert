#version 330 core

// Input
layout(location = 0) in vec3 vertexPosition;
layout(location = 3) in vec4 joint;
layout(location = 4) in vec4 jointWeight;

uniform mat4 lightSpaceMatrix;
uniform mat4 model;
uniform mat4 jointMatrices[25]; //joint matrice

void main() {
    mat4 skinMat =
          jointWeight.x * jointMatrices[int(joint.x)]
        + jointWeight.y * jointMatrices[int(joint.y)]
        + jointWeight.z * jointMatrices[int(joint.z)] 
        + jointWeight.w * jointMatrices[int(joint.w)]; //linear blend skinning

    gl_Position = lightSpaceMatrix * model * skinMat * vec4(vertexPosition, 1.0); //depth from suns POV
}