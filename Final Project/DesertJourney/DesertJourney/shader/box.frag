#version 330 core

// TODO: To add UV input to this fragment shader 
in vec2 uv;
in vec3 worldNormal;

// TODO: To add the texture sampler
uniform vec3 sunDirection;   //direction of light 
uniform vec3 sunIntensity;   //irradiance E
uniform vec3 ambientLight;   //sky light  (ambient)
uniform sampler2D textureSampler;

out vec3 finalColor;

const float pi = 2 * acos(0); // more accurate than 3.14

void main()
{
	//  L(x,.)=(P_d/pi) * (N.L) * Phi/(4 * pi * r^2) -- Lab 3's Lambertian model
	//sun == infinite distance = L is same for everywhere
	// Phi/(4 * pi * r^2) = Constant C
	// = L(x,.)=(P_d/pi) * (N.L) * C
	vec3 C = sunIntensity;
	vec3 P_d = pow(texture(textureSampler, uv).rgb, vec3(2.2)); // texture to linear(Lab 3)
	vec3 N = normalize(worldNormal);
	vec3 L = normalize(-sunDirection);         // direction towards sun
	float cosine = max(dot(N, L), 0);          //back faces get no light 

	vec3 rad = (P_d/pi) * cosine * C; //direct light
    //rad *= findShadow(); //shadow mapping todo
	rad += P_d * ambientLight; //sky light

	// tone mapping + gamma correction (Lab 3)
	vec3 tone_mapping = rad/(1 + rad);
	float gamma =2.2;
	finalColor = pow(tone_mapping, vec3(1/gamma));
}
 