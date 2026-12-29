#version 330 core

// Input
in vec2 uv;

uniform sampler2D sceneTexture;//drawn off screen
uniform sampler2D bloomTexture;// blur
uniform sampler2D ambientTexture;
uniform sampler2D occlusionTexture;// 1 = open, 0 = enclosed
uniform sampler2D rayTexture;// 1 = lit, 0 = shadow for alpha rhgb = reflection
uniform float bloomStrength; //0 when off
uniform float occlusionStrength;
uniform int showOcclusion;
uniform int rayOn;// G
uniform float rayBlend;//x/z

// Output
out vec3 finalColor;

void main() {
    float occlusion = texture(occlusionTexture, uv).r;
    if (showOcclusion == 1) { finalColor = vec3(occlusion); return; }
    vec3 rad = texture(sceneTexture, uv).rgb; // light (>1 = bloom)
    vec3 ambient = texture(ambientTexture, uv).rgb;
    if (rayOn == 1) { //ray tracer
        vec4 ray = texture(rayTexture, uv);
        vec3 traced = ambient + (rad - ambient) * ray.a; //soft shadow
        if (ray.r + ray.g + ray.b > 0.0) traced = mix(traced, ray.rgb, 0.8); //mirror reflection (water)
        rad = mix(rad, traced, rayBlend); //fade between OpenGL & RT
    }
    rad -= ambient * (1.0 - occlusion) * occlusionStrength; //remove ambient
    rad = max(rad, vec3(0.0)); //no negative ligt
    rad += bloomStrength * texture(bloomTexture, uv).rgb; // add glow (bloom)
    // tone mapping + gamma correction (Lab 3)
    vec3 tone_mapping = rad/(1 + rad); // tone mapping (Lab 3)
    float gamma = 2.2; //gamma correction (Lab 3)
    finalColor = pow(tone_mapping, vec3(1/gamma));
}