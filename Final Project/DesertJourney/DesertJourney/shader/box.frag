#version 330 core

// TODO: To add UV input to this fragment shader 
in vec2 uv;
in vec3 worldNormal;
in vec3 worldPosition;
in vec4 fragPosLightSpace;

// TODO: To add the texture sampler
uniform vec3 sunDirection;   //direction of light 
uniform vec3 sunIntensity;   //Constant C
uniform vec3 ambientLight;   //sky light  (ambient)
uniform vec3 cameraPosition;
uniform vec3 fogColor;
uniform float dustHeight;
uniform float fogStart;
uniform float fogEnd;
uniform vec3 emissiveColor;
uniform sampler2D textureSampler;
uniform int isRune; //yes = 1
uniform vec3 skyColor;


//shadows
uniform mat4 lightSpaceMatrix;
uniform sampler2D shadowMap;

//output
layout(location = 0) out vec3 finalColor;
layout(location = 1) out vec4 sceneNormal;
layout(location = 2) out vec3 sceneAmbient;

const float pi = 2 * acos(0); // more accurate than 3.14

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
    vec3 t = pow(min(screenColor, vec3(0.97)), vec3(2.2)); // undo gamma 
    return t/(1.0 - t);//undo rad/(1+rad)
}

void main()
{
	//  L(x,.)=(P_d/pi) * (N.L) * Phi/(4 * pi * r^2) -- Lab 3's Lambertian model
	//sun == infinite distance = L is same for everywhere
	// Phi/(4 * pi * r^2) = Constant C
	// = L(x,.)=(P_d/pi) * (N.L) * C
	vec3 C = sunIntensity;
	vec4 texel = texture(textureSampler, uv);
	if (texel.a < 0.5) discard; // leaf (see through)
	vec3 P_d = pow(texel.rgb, vec3(2.2));// texture to linear (Lab 3)
	vec3 N = normalize(worldNormal);
	if (!gl_FrontFacing) N = -N;
	vec3 L = normalize(-sunDirection);// direction towards sun
	float cosine = max(dot(N, L), 0);//back faces get no light 

	vec3 rad = (P_d/pi) * cosine * C; //direct light
    rad *= findShadow(cosine); //shadow mapping todo
	rad += P_d * ambientLight; //sky light

	finalColor = rad;
	//sandstorm
    float dist = length(worldPosition - cameraPosition);
    float distanceAmount = smoothstep(fogStart, fogEnd, dist);// more = further
    float heightAmount = exp(-max(worldPosition.y - dustHeight, 0.0) * 0.15); // less above dustheight
    float dustAmount = distanceAmount * mix(1.0, heightAmount, 1.0 - distanceAmount); //full at edge
    finalColor = mix(finalColor, screenToLight(fogColor), dustAmount);
	sceneAmbient = P_d * ambientLight * (1.0 - dustAmount); 
	if (emissiveColor != vec3(0.0)) {
		sceneAmbient = vec3(0.0); //no AO for beacon/ruins
		if (isRune == 1) {
			finalColor = mix(emissiveColor, screenToLight(fogColor), dustAmount);
		} else {//beacon
			float beamHeight = clamp((worldPosition.y - cameraPosition.y)/160.0, 0.0, 1.0); // 0 at eye level, 1 at top
			finalColor = screenToLight(mix(emissiveColor, skyColor, 0.8 * beamHeight));//more haze at top 
		}
	}
	sceneNormal = vec4(N, 0.0); // 0 = diffuse surface
}
 