#version 330 core

// tests 16 points on doem above surface (each pixel), more enclosed = lower val

// Input
in vec2 uv;

uniform sampler2D depthTexture;
uniform sampler2D normalTexture;
uniform sampler2D noiseTexture;//4x4 random rotations
uniform vec3 kernel[16];// sample offsets(z = away from surface)
uniform mat4 projection;//view to screen
uniform mat4 inverseProjection;//screen to view
uniform mat4 view;
uniform vec2 noiseScale;//repeat4x4
uniform float radius;//domesize 
uniform float bias;//for flat 

// Output
out float occlusion; // 1 = open, 0 = enclosed

// rebuilds position from depth
vec3 viewPositionFromDepth(vec2 coord) {
    float depth = texture(depthTexture, coord).r;
    vec4 clip = vec4(coord * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0); 
    vec4 viewPos = inverseProjection * clip; //undo
    return viewPos.xyz/viewPos.w;
}

void main() {
    if (texture(depthTexture, uv).r >= 1.0) { occlusion = 1.0; return; } // sky
    vec3 position = viewPositionFromDepth(uv); //this pixel pos
    vec3 normal = normalize(mat3(view) * texture(normalTexture, uv).rgb);
    vec3 randomVec = normalize(texture(noiseTexture, uv * noiseScale).xyz); //random rotation (stop banding)
    vec3 tangent = normalize(randomVec - normal * dot(randomVec, normal)); 
    vec3 bitangent = cross(normal, tangent);
    mat3 TBN = mat3(tangent, bitangent, normal);//turns kernel to face normal
    float blocked = 0.0;
    for (int i = 0; i < 16; i++) {
        vec3 samplePos = position + TBN * kernel[i] * radius; // test
        vec4 offset = projection * vec4(samplePos, 1.0); //sample to screen
        offset.xyz /= offset.w;
        vec2 sampleUV = offset.xy * 0.5 + 0.5;
        float sceneZ = viewPositionFromDepth(sampleUV).z;
        float rangeCheck = smoothstep(0.0, 1.0, radius/abs(position.z - sceneZ));// ignore if too far
        blocked += (sceneZ >= samplePos.z + bias ? 1.0 : 0.0) * rangeCheck;// hidden = blocked
    }
    occlusion = 1.0 - blocked/16.0; //1=open
}