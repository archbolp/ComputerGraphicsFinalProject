#version 330 core

// Input
layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexNormal;
layout(location = 2) in vec2 vertexUV;
layout(location = 3) in vec4 joint;
layout(location = 4) in vec4 jointWeight;

// Output data, to be interpolated for each fragment
out vec3 worldPosition;
out vec3 worldNormal;

uniform mat4 MVP;
uniform mat4 jointMatrices[25]; //joint matrice per joint, 25 from gltf

void main() {
    mat4 skinMat =
          jointWeight.x * jointMatrices[int(joint.x)]
        + jointWeight.y * jointMatrices[int(joint.y)]
        + jointWeight.z * jointMatrices[int(joint.z)] 
        + jointWeight.w * jointMatrices[int(joint.w)]; // linear blend skinning = sum of joint matrices

    //skin matrix
    vec4 skinPos = skinMat * vec4(vertexPosition, 1.0);
    vec3 skinNormal   = normalize(mat3(skinMat) * vertexNormal);

    // Transform vertex (skin)
    gl_Position =  MVP * skinPos;

    // World-space geometry (skin)
    worldPosition = skinPos.xyz;
    worldNormal = skinNormal;
}
