#version 330 core

in vec2 uv;
in vec3 worldNormal;
in vec3 worldPosition;
in vec4 fragPosLightSpace;

uniform sampler2D textureSampler;
uniform vec3 sunDirection;
uniform vec3 sunIntensity;
uniform vec3 ambientLight;
uniform vec3 cameraPosition;
uniform vec3 fogColor;
uniform float dustHeight;
uniform float fogStart;
uniform float fogEnd;

//shadows 
uniform sampler2D shadowMap;

layout(location = 0) out vec3 finalColor;
layout(location = 1) out vec4 sceneNormal;
layout(location = 2) out vec3 sceneAmbient;

const float pi = 2 * acos(0);

float findShadow(float cosine) {
    if (fragPosLightSpace.w <=0) // behind light
        return 1;
	vec3 position = fragPosLightSpace.xyz/fragPosLightSpace.w;
    position = position * 0.5 + 0.5;
    if (position.x < 0 || position.x > 1 || position.y > 1 || position.y < 0 || position.z > 1 || position.z < 0)
        return 1; //frustum check
    float depth = position.z;
	float bias = max(5e-3 * (1.0 - cosine), 1e-3); //1e-3 //shadow acne fix, bias depends on angle instead of fixed 1e-3


	//PCF to get rid of jagged edges (smoothing)
	vec2 shadowPixelSize = 1.0/textureSize(shadowMap, 0); //shadow map size
	float shadow = 0.0;
    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            float existingDepth = texture(shadowMap, position.xy + vec2(x, y) * shadowPixelSize).r; //nearest depth vs this depth
            shadow += (depth >= existingDepth + bias) ? 0.2 : 1.0;   // from assignemtn 1e -3
        }
    }
    return shadow/9.0;
}

vec3 screenToLight(vec3 screenColor) { //for post processing, og ligth vals 
    vec3 t = pow(min(screenColor, vec3(0.999)), vec3(2.2)); // undo gamma 
    return t/(1.0 - t);//undo rad/(1+rad)
}

void main()
{
    //  L(x,.)=(P_d/pi) * (N.L) * Phi/(4 * pi * r^2) -- Lab 3's Lambertian model
	vec3 C = sunIntensity;
    vec3 P_d = pow(texture(textureSampler, uv).rgb, vec3(2.2));
	vec3 N = normalize(worldNormal); //no longer flat
	vec3 L = normalize(-sunDirection);
	float cosine = max(dot(N, L), 0);
	vec3 rad = (P_d/pi) * cosine * C;
	rad *= findShadow(cosine);
	rad += P_d * ambientLight;
	
	finalColor = rad;
    //sandstorm
    float dist = length(worldPosition - cameraPosition);
    float distanceAmount = smoothstep(fogStart, fogEnd, dist);// more = further
    float heightAmount = exp(-max(worldPosition.y - dustHeight, 0.0) * 0.15); // less above dustheight
    float dustAmount = distanceAmount * mix(1.0, heightAmount, 1.0 - distanceAmount); //full at edge
    finalColor = mix(finalColor, screenToLight(fogColor), dustAmount);
    sceneNormal = vec4(N, 0.0);//difuse
    sceneAmbient = P_d * ambientLight * (1.0 - dustAmount);
}