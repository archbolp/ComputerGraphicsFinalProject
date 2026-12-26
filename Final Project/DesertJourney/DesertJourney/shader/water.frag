#version 330 core
in vec3 worldPosition;

uniform vec3 cameraPosition;
uniform vec3 skyColor;
uniform vec3 fogColor;
uniform float fogStart;
uniform float fogEnd;
uniform float dustHeight;

layout(location = 0) out vec3 finalColor;
layout(location = 1) out vec4 sceneNormal;
layout(location = 2) out vec3 sceneAmbient;

vec3 screenToLight(vec3 screenColor) { //for post processing, og ligth vals 
    vec3 t = pow(min(screenColor, vec3(0.999)), vec3(2.2)); // undo gamma 
    return t/(1.0 - t);//undo rad/(1+rad)
}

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
	finalColor = screenToLight(finalColor);
	sceneNormal = vec4(0.0, 1.0, 0.0, 1.0); // mirror (1)
	sceneAmbient = vec3(0.0); //no AO for beacon/ruins
}