#version 330 core

in vec2 uv;

uniform sampler2D textureSampler;

layout(location = 0) out vec4 fragColor;
layout(location = 1) out vec4 sceneNormal;
layout(location = 2) out vec3 sceneAmbient;

vec3 screenToLight(vec3 screenColor) { //for post processing, og ligth vals 
    vec3 t = pow(min(screenColor, vec3(0.92)), vec3(2.2)); // undo gamma 
    return t/(1.0 - t);//undo rad/(1+rad)
}

void main()
{
    fragColor = vec4(screenToLight(texture(textureSampler, uv).rgb), 1.0); // sky picture -> light value (post.frag turns it back)
    sceneNormal = vec4(0.0); //no normal
	sceneAmbient = vec3(0.0); //no AO for beacon/ruins
} 