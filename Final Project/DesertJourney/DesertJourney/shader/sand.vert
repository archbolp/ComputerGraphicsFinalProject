#version 330 core

//Input
layout(location = 0) in vec3 vertexPosition;

uniform mat4 MVP;
uniform float uvScale;
uniform mat4 lightSpaceMatrix;
uniform vec2 chunkOffset;
uniform vec2 poolCentre;
uniform float poolRadius;
uniform float poolLevel;
uniform float poolShore;

//Output
out vec2 uv;
out vec3 worldNormal;
out vec3 worldPosition;
out vec4 fragPosLightSpace;

float duneHeight(float x, float z) {
	float h = 0.0;
	h += 4.0 * sin(x * 0.0333 + z * 0.0133);
	h += 2.0 * sin(x * 0.0200 - z * 0.0467 + 1.3);
	h += 0.8 * sin(x * 0.1000 + z * 0.0733 + 2.1);
	h += 0.1 * sin(x * 0.60 - z * 0.40);
	float distToPool = length(vec2(x, z) - poolCentre);  //flatten dools around oasis
	float basin = smoothstep(poolRadius, poolRadius + poolShore, distToPool); // 0 in pool, 1 in dunes
	h = mix(poolLevel - 1.0, h, basin); //sum of sine vals
	return h;
}

vec3 duneNormal(float x, float z) {
	float e = 0.1;
	vec3 Tx = vec3(2.0 * e, duneHeight(x + e, z) - duneHeight(x - e, z), 0.0); // x slope
	vec3 Tz = vec3(0.0, duneHeight(x, z + e) - duneHeight(x, z - e), 2.0 * e); // z slope
	return normalize(cross(Tz, Tx)); // cross product (like lab 3)
}

void main()
{
    vec3 worldPos = vertexPosition + vec3(chunkOffset.x, 0.0, chunkOffset.y);// moves grid to its chunk
	worldPos.y = duneHeight(worldPos.x, worldPos.z);//raise y ax
	gl_Position = MVP * vec4(worldPos, 1.0);
	uv = worldPos.xz * uvScale;
	worldNormal = duneNormal(worldPos.x, worldPos.z);
	worldPosition = worldPos;
	fragPosLightSpace = lightSpaceMatrix * vec4(worldPos, 1);
}