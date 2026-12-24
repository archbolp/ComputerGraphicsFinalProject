#version 330 core
in vec3 worldPosition;

uniform vec3 cameraPosition;
uniform vec3 skyColor;
uniform vec3 fogColor;
uniform float fogStart;
uniform float fogEnd;
uniform float dustHeight;

out vec3 finalColor;

void main() {
	vec3 deepWater = vec3(0.05, 0.25, 0.30);
	vec3 N = vec3(0.0, 1.0, 0.0); // flat water
	vec3 V = normalize(cameraPosition - worldPosition);// towards camera
	float fresnel = pow(1.0 - max(dot(N, V), 0.0), 3.0); // more reflection at shallow angles
	finalColor = mix(deepWater, skyColor, 0.2 + 0.8 * fresnel); //temp (fresnel )
	//sandstorm
	float dist = length(worldPosition - cameraPosition);
	float distanceAmount = smoothstep(fogStart, fogEnd, dist);
	float heightAmount = exp(-max(worldPosition.y - dustHeight, 0.0) * 0.15);
	float dustAmount = distanceAmount * mix(1.0, heightAmount, 1.0 - distanceAmount);
	finalColor = mix(finalColor, fogColor, dustAmount);
}