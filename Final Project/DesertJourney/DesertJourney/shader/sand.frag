#version 330 core

in vec2 uv;

uniform sampler2D textureSampler;
uniform vec3 sunDirection;
uniform vec3 sunIntensity;
uniform vec3 ambientLight;

out vec3 finalColor;

const float pi = 2 * acos(0);

void main()
{
    //  L(x,.)=(P_d/pi) * (N.L) * Phi/(4 * pi * r^2) -- Lab 3's Lambertian model
    vec3 P_d = pow(texture(textureSampler, uv).rgb, vec3(2.2));
	vec3 N = vec3(0.0, 1.0, 0.0);// flat so straight up
	vec3 L = normalize(-sunDirection);
	float cosine = max(dot(N, L), 0);
	vec3 rad = (P_d/pi) * cosine * sunIntensity + P_d * ambientLight;
	vec3 tone_mapping = rad/(1 + rad);
	finalColor = pow(tone_mapping, vec3(1/2.2));
}