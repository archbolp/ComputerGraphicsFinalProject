#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/string_cast.hpp>

// GLTF model loader
#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <tiny_gltf.h>

#include <render/shader.h>

#include <vector>
#include <iostream>
#include <iomanip>
#define _USE_MATH_DEFINES
#include <math.h>

#include <fstream>
#include <sstream>
#include <algorithm>

#include <map>
#include <cstdlib>
#include <omp.h> //OPENMP

#define BUFFER_OFFSET(i) ((char *)NULL + (i))

static GLFWwindow *window;
static int windowWidth = 1024;
static int windowHeight = 768;

static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode);
static void cursor_callback(GLFWwindow *window, double xpos, double ypos);

// Camera
// default static glm::vec3 eye_center(0.0f, 100.0f, 400.0f);
// default static glm::vec3 lookat(0.0f, 0.0f, 0.0f);
static glm::vec3 eye_center(15.0f, 2.0f, 15.0f);
static glm::vec3 lookat(0.0f, 0.0f, 0.0f);
static glm::vec3 up(0.0f, 1.0f, 0.0f);
static float FoV = 45.0f;
static float zNear = 0.1f;
static float zFar = 1000.0f; 
static bool freeCam = false; //3rd person free cam C toggle

// View control
static float viewAzimuth = -2.356f;	// left/right 
static float viewPolar = -0.17f;	// up/down in radians 
static float viewDistance = 6.0f;	// orbit distance 
static float moveSpeed = 5.0f;		
static float turnSpeed = 1.5f;		// radians
static float mouseSensitivity = 0.003f;	// radians per pixel

// Lighting  
static glm::vec3 lightIntensity(5e6f, 5e6f, 5e6f);
static glm::vec3 lightPosition(-275.0f, 500.0f, 800.0f);
//Sun
static glm::vec3 sunDirection = glm::normalize(glm::vec3(-0.4f, -1.0f, -0.3f)); // direction os sunlight
static glm::vec3 sunIntensity(8.0f, 7.6f, 7.0f);   // sun intentsity 
static glm::vec3 ambientLight(0.25f, 0.30f, 0.40f); // light from sky and ground reflection

//Day/Night 
static float timeOfDay = 10.0f; // 24 hr
static float daySpeed = 0.2f; // 1 day = 2 min
static float sunTilt = 0.4f; // tilted 
static bool pauseTime = false; // T to toggle on off

//Shadows
static glm::vec3 lightUp(0, 0, 1);
static int shadowMapWidth = 3072; //fixed res (larger map for endless project) //2048
static int shadowMapHeight = 3072; //2048
static GLuint FBO = 0; //Framebuffer ID 
static GLuint shadowDepth = 0; //dpepth texture ID 
static float shadowSize = 30.0f; // shadow around the camera (each side) //30
static float depthNear = 1.0f;// temps //near plane for shadow map
static float depthFar = 100.0f; //far plane for shadow map (beyond this no shadow)
static bool saveDepth = false; 

// Animation 
static bool playAnimation = true;
static float playbackSpeed = 2.0f;
static int foxAni = 0; //0 = rest, 1 == wlak, 2 == run

//Sand
static int chunkRadius = 3; //number of chunks eahc side of camera + current
static float ruinScale = 1.75f;

//Sand storm
static glm::vec3 fogColor(0.69f, 0.63f, 0.52f);
static float fogStart = 80.0f; //start
static float fogEnd = 185.0f; //end
static float dustHeight = 4.0f;
static glm::vec3 skyColor(0.62f, 0.78f, 0.92f);

//landmark
static glm::vec2 beaconDirection = glm::normalize(glm::vec2(1.0f, -1.0f)); // fixed
static float beaconDistance = 300.0f; //fixed dist
//static glm::vec3 beaconColor(0.55f, 0.85f, 1.0f);  // glow blue
static glm::vec3 beaconColor(0.95f, 0.97f, 1.0f); //white
 
//Oasis
static glm::vec2 poolCentre = glm::vec2(15.0f, 15.0f) + beaconDirection * 200.0f; // 100m from start towards beacon
static float poolRadius = 20.0f;
static float poolLevel = -3.0f; // water height
static float poolShore = 25.0f; //slope width 

//Fox
static float foxScale = 0.01f;
static glm::vec3 foxPosition(20.0f, 0.0f, 18.0f); //start
static float foxFace = 0.0f;//direction fox faces

//screen framebuffer
static GLuint sceneFBO = 0;//image
static GLuint sceneColor = 0;// >1 for bloom
static GLuint sceneDepth = 0; //depth buffer (AO & Ray trae)
static int fbWidth = 0;//screensize
static int fbHeight = 0;

//Bloom
static GLuint bloomFBO[2] = {0, 0};//2half framebuffers for blur
static GLuint bloomColor[2] = {0, 0}; //colour textures
static int bloomWidth = 0;//halfscreen
static int  bloomHeight = 0;
static float bloomThreshold = 3.0f;
static float bloomStrength = 0.5f;//glow added back
static bool bloomOn = false; // B toggle
static bool bloomOnly = false; //V toggle

//Ambient Occlusion
static GLuint sceneNormal = 0;//0 = diffuse, 1= mirror
static GLuint occlusionFBO[2] = {0, 0};//2half framebuffers for blur
static GLuint occlusionColor[2] = {0, 0};//tex 1 = open 0 = closed
static int occlusionWidth = 0;
static int occlusionHeight = 0;
static float occlusionRadius = 1.5f;//1.0f how far around each pixel to check
static float occlusionBias = 0.05f;//offset (for flat surfaces)
static bool occlusionOnly = false;
static GLuint sceneAmbient = 0;//sky
static bool occlusionOn = true; //O toggle
static float occlusionStrength = 1.5f;//1.0f //darkness

//Ray tracer
static GLuint rayFBO = 0;//small FBO
static GLuint rayNormal = 0;//1/5 sixe
static GLuint rayDepth = 0;//1/5 size
static int rayWidth = 0;//1/5 screen
static int rayHeight = 0;
static bool rayOn = false;//G toggle
static float rayBlend = 1.0f;//1=full RT
static int shadowSamples = 6; //rays //8
static float sunRadius = 0.1f; //bigger = softer shadows
static glm::vec3 ruinColor(0.6f, 0.5f, 0.4f); //reflectiosn
static GLuint rayTexture = 0;//results sent to GPU

//direction of camera view from polar and azimuth angles
static glm::vec3 getViewDirection() {
	return glm::vec3(cos(viewPolar) * cos(viewAzimuth), sin(viewPolar), cos(viewPolar) * sin(viewAzimuth));
}

//dune height for terrain gen
static float duneHeight(float x, float z) {
	float h = 0.0f;
	h += 4.0f * sin(x * 0.0333f + z * 0.0133f);//large
	h += 2.0f * sin(x * 0.0200f - z * 0.0467f + 1.3f);//large in different direction
	h += 0.8f * sin(x * 0.1000f + z * 0.0733f + 2.1f);//med
	h += 0.1f * sin(x * 0.60f - z * 0.40f); //small 
	float distToPool = glm::length(glm::vec2(x, z) - poolCentre); //flatten dools around oasis
	float basin = glm::smoothstep(poolRadius, poolRadius + poolShore, distToPool); // 0 in pool, 1 in dunes
	h = glm::mix(poolLevel - 1.0f, h, basin); //sum of sine vals
	return h;
};

static void updateSun(float deltaTime) {
	if (!pauseTime) {
		timeOfDay = fmod(timeOfDay + daySpeed * deltaTime, 24.0f); //update clock
	}
	float angle = (timeOfDay - 6.0f) / 24.0f * 2.0f * M_PI; //0 = sunrise, pi = sunset
	glm::vec3 toSun(cos(angle), sin(angle), 0.0f);
	toSun = glm::vec3(toSun.x, toSun.y * cos(sunTilt), toSun.y * sin(sunTilt)); // tilt towards +z
	sunDirection = -glm::normalize(toSun); //light direction
}

static void updateCamera(float deltaTime) {
	if (freeCam) { // free cam
		float speed = moveSpeed;
		if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) speed *= 4.0f;
		glm::vec3 forward(cos(viewAzimuth), 0.0f, sin(viewAzimuth));
		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) eye_center += forward * speed * deltaTime;
		if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) eye_center -= forward * speed * deltaTime;
		if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) viewAzimuth -= turnSpeed * deltaTime;
		if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) viewAzimuth += turnSpeed * deltaTime;
		eye_center.y = duneHeight(eye_center.x, eye_center.z) + 1.0f; 
		lookat = eye_center + getViewDirection();
		foxAni = 0; // stand ani
		return;
	}
	float speed = moveSpeed;
	if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) { //shift to run
		speed *= 4.0f; // run speed
	}
	glm::vec3 forward(cos(viewAzimuth), 0.0f, sin(viewAzimuth));
	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) {
		foxPosition += forward * speed * deltaTime; //forward
	}
	if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) {
		foxPosition -= forward * speed * deltaTime; //back
	}
	if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) {
		viewAzimuth -= turnSpeed * deltaTime; //left
	}
	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) {
		viewAzimuth += turnSpeed * deltaTime; // right
	}
	bool moving = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS;
	bool running = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
	if (!moving) foxAni = 0;  // stand
	else if (running) foxAni = 2; //run
	else foxAni = 1;//walk
	float distToPool = glm::length(glm::vec2(foxPosition.x, foxPosition.z) - poolCentre);
	float ground = duneHeight(foxPosition.x, foxPosition.z);
	if (distToPool < poolRadius + poolShore * 0.5f) ground = glm::max(ground, poolLevel); // only float on the water, else dune height
	foxPosition.y = ground;
	foxFace = 1.5708f - viewAzimuth; //fox face = smae as camera direction

	//3P camera behind fox
	eye_center = foxPosition - getViewDirection() * viewDistance;
	eye_center.y = glm::max(eye_center.y, duneHeight(eye_center.x, eye_center.z) + 0.5f);
	lookat = foxPosition + glm::vec3(0.0f, 0.5f, 0.0f); //behind
}

static bool chunkBehindCamera(int chunkX, int chunkZ, float chunkSize) { //checks for chunks behind where camera facing
	glm::vec2 forward(cos(viewAzimuth), sin(viewAzimuth));//camera facing
	glm::vec2 centre((chunkX + 0.5f) * chunkSize, (chunkZ + 0.5f) * chunkSize);
	glm::vec2 toChunk = centre - glm::vec2(eye_center.x, eye_center.z);
	return glm::dot(toChunk, forward) < -chunkSize;
}

static GLuint LoadTextureTileBox(const char *texture_file_path) {
    int w, h, channels;
    uint8_t* img = stbi_load(texture_file_path, &w, &h, &channels, 3);
    GLuint texture;
    glGenTextures(1, &texture);  
    glBindTexture(GL_TEXTURE_2D, texture);  

    // To tile textures on a box, we set wrapping to repeat
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);	
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    if (img) {
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, img);
        glGenerateMipmap(GL_TEXTURE_2D);
    } else {
        std::cout << "Failed to load texture " << texture_file_path << std::endl;
    }
    stbi_image_free(img);

    return texture;
}

static GLuint LoadTextureAlpha(const char *texture_file_path) { // keeps transparency (leaves)
    int w, h, channels;
    uint8_t* img = stbi_load(texture_file_path, &w, &h, &channels, 4); 
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    if (img) {
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, img);
        glGenerateMipmap(GL_TEXTURE_2D);
    } else {
        std::cout << "Failed to load texture " << texture_file_path << std::endl;
    }
    stbi_image_free(img);
    return texture;
}

static void makeFBO() {
	glGenTextures(1, &shadowDepth); // depth texture (store for later)
	glBindTexture(GL_TEXTURE_2D, shadowDepth); //bind tex to depth
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, shadowMapWidth, shadowMapHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL); //storage
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER); // outside map = lit
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
	float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
	glGenFramebuffers(1, &FBO); // new framebuffer
	glBindFramebuffer(GL_FRAMEBUFFER, FBO); //bind to fbo
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowDepth, 0); //attach texture to fbo
	glDrawBuffer(GL_NONE); //no colour
	glReadBuffer(GL_NONE);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

// hidden HDR image drawn off screen (normal, colour, depth)
static void makeSceneFBO() {
	glfwGetFramebufferSize(window, &fbWidth, &fbHeight); //screen size
	//colour >1.0
	glGenTextures(1, &sceneColor);
	glBindTexture(GL_TEXTURE_2D, sceneColor); 
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, fbWidth, fbHeight, 0, GL_RGBA, GL_FLOAT, NULL); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	//normal
	glGenTextures(1, &sceneNormal);
	glBindTexture(GL_TEXTURE_2D, sceneNormal);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, fbWidth, fbHeight, 0, GL_RGBA, GL_FLOAT, NULL); //storage
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	//ambient (AO darkens)
	glGenTextures(1, &sceneAmbient);
	glBindTexture(GL_TEXTURE_2D, sceneAmbient);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, fbWidth, fbHeight, 0, GL_RGBA, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	//depth (AO & RT read)
	glGenTextures(1, &sceneDepth);
	glBindTexture(GL_TEXTURE_2D, sceneDepth);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, fbWidth, fbHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL); //storage
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glGenFramebuffers(1, &sceneFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, sceneFBO);//bind to fbo
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sceneColor, 0);//colour (0)
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, sceneNormal, 0); //normals (1)
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, sceneAmbient, 0);//ambient (2)
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, sceneDepth, 0);//depth
	GLenum attachments[3] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2};
	glDrawBuffers(3, attachments); //draw to both
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

static void makeBloomFBO() { //2 half textures +buffers, image bounces between them
	bloomWidth = fbWidth/2;
	bloomHeight = fbHeight/2;
	for (int i = 0; i < 2; i++) {
		glGenTextures(1, &bloomColor[i]); // colour texture
		glBindTexture(GL_TEXTURE_2D, bloomColor[i]);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, bloomWidth, bloomHeight, 0, GL_RGBA, GL_FLOAT, NULL); //storage
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glGenFramebuffers(1, &bloomFBO[i]); // new framebuffer
		glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[i]);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, bloomColor[i], 0); //attach colour
	}
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

//2 half textures +buffers AO blur
static void makeOcclusionFBO() {
	occlusionWidth = fbWidth/2;
	occlusionHeight = fbHeight/2;
	for (int i = 0; i < 2; i++) {
		glGenTextures(1, &occlusionColor[i]);
		glBindTexture(GL_TEXTURE_2D, occlusionColor[i]);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_R16F, occlusionWidth, occlusionHeight, 0, GL_RED, GL_FLOAT, NULL); //one per pixel
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glGenFramebuffers(1, &occlusionFBO[i]);
		glBindFramebuffer(GL_FRAMEBUFFER, occlusionFBO[i]);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, occlusionColor[i], 0);
	}
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

static void makeRayFBO() {//small framebuffer, copies scene normals + depth for RT
	rayWidth = fbWidth/5;//1/5 //change back if needed
	rayHeight = fbHeight/5;
	glGenTextures(1, &rayNormal);
	glBindTexture(GL_TEXTURE_2D, rayNormal);//n
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, rayWidth, rayHeight, 0, GL_RGBA, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glGenTextures(1, &rayDepth);
	glBindTexture(GL_TEXTURE_2D, rayDepth);//d
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, rayWidth, rayHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glGenFramebuffers(1, &rayFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, rayFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rayNormal, 0);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, rayDepth, 0);
	glGenTextures(1, &rayTexture);
	glBindTexture(GL_TEXTURE_2D, rayTexture);//results (rgb = reflection & alpha = visiibility)
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, rayWidth, rayHeight, 0, GL_RGBA, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

static void saveDepthTexture(GLuint fbo, std::string filename) {
    int width = shadowMapWidth;
    int height = shadowMapHeight;
	if (shadowMapWidth == 0 || shadowMapHeight == 0) {
		width = windowWidth;
		height = windowHeight;
	}
    int channels = 3;

    std::vector<float> depth(width * height);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glReadPixels(0, 0, width, height, GL_DEPTH_COMPONENT, GL_FLOAT, depth.data());
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    std::vector<unsigned char> img(width * height * 3);
    for (int i = 0; i < width * height; ++i) img[3*i] = img[3*i+1] = img[3*i+2] = depth[i] * 255;

    stbi_write_png(filename.c_str(), width, height, channels, img.data(), width * channels);
}

struct Sky {
    glm::vec3 position;
    glm::vec3 scale;

    GLfloat vertex_buffer_data[72] = {
        // Front 
        -1,-1, 1,   1,-1, 1,   1, 1, 1,  -1, 1, 1,
        // Back 
         1,-1,-1,  -1,-1,-1,  -1, 1,-1,   1, 1,-1,
        // Left 
        -1,-1,-1,  -1,-1, 1,  -1, 1, 1,  -1, 1,-1,
        // Right 
         1,-1, 1,   1,-1,-1,   1, 1,-1,   1, 1, 1,
        // Top
        -1, 1, 1,   1, 1, 1,   1, 1,-1,  -1, 1,-1,
        // Bottom 
        -1,-1,-1,  1,-1,-1,  1,-1, 1,  -1,-1, 1
    };

    GLuint index_buffer_data[36] = {
         0, 1, 2,   0, 2, 3,
         4, 5, 6,   4, 6, 7,
         8, 9,10,   8,10,11,
        12,13,14,  12,14,15,
        16,17,18,  16,18,19,
        20,21,22,  20,22,23
    };
GLfloat uv_buffer_data[48] = {};
    GLuint vertexArrayID = 0, vertexBufferID = 0, indexBufferID = 0, uvBufferID = 0;
    GLuint textureID = 0, programID = 0, mvpMatrixID = 0, textureSamplerID = 0;

    void initialize();
    void render(glm::mat4 projectionMatrix, glm::mat4 viewMatrix, glm::vec3 cameraPosition);
    void cleanup();
};

void Sky::initialize() {
    position = glm::vec3(0.0f);
    scale = glm::vec3(zFar * 0.5f); //big enpugh to cover buildings

    const float e = 0.001f; //fixes sky clipping issue 
    // Front
    uv_buffer_data[0] = 1.0f/4.0f + e; uv_buffer_data[1] = 2.0f/3.0f - e;
    uv_buffer_data[2] = 2.0f/4.0f - e; uv_buffer_data[3] = 2.0f/3.0f - e;
    uv_buffer_data[4] = 2.0f/4.0f - e; uv_buffer_data[5] = 1.0f/3.0f + e;
    uv_buffer_data[6] = 1.0f/4.0f + e; uv_buffer_data[7] = 1.0f/3.0f + e;

    // Back
    uv_buffer_data[8]  = 3.0f/4.0f + e; uv_buffer_data[9]  = 2.0f/3.0f - e;
    uv_buffer_data[10] = 4.0f/4.0f - e; uv_buffer_data[11] = 2.0f/3.0f - e;
    uv_buffer_data[12] = 4.0f/4.0f - e; uv_buffer_data[13] = 1.0f/3.0f + e;
    uv_buffer_data[14] = 3.0f/4.0f + e; uv_buffer_data[15] = 1.0f/3.0f + e;

    // Left
    uv_buffer_data[16] = 0.0f/4.0f + e; uv_buffer_data[17] = 2.0f/3.0f - e;
    uv_buffer_data[18] = 1.0f/4.0f - e; uv_buffer_data[19] = 2.0f/3.0f - e;
    uv_buffer_data[20] = 1.0f/4.0f - e; uv_buffer_data[21] = 1.0f/3.0f + e;
    uv_buffer_data[22] = 0.0f/4.0f + e; uv_buffer_data[23] = 1.0f/3.0f + e;

    // Right
    uv_buffer_data[24] = 2.0f/4.0f + e; uv_buffer_data[25] = 2.0f/3.0f - e;
    uv_buffer_data[26] = 3.0f/4.0f - e; uv_buffer_data[27] = 2.0f/3.0f - e;
    uv_buffer_data[28] = 3.0f/4.0f - e; uv_buffer_data[29] = 1.0f/3.0f + e;
    uv_buffer_data[30] = 2.0f/4.0f + e; uv_buffer_data[31] = 1.0f/3.0f + e;

    // Top
    uv_buffer_data[32] = 1.0f/4.0f + e; uv_buffer_data[33] = 1.0f/3.0f - e;
    uv_buffer_data[34] = 2.0f/4.0f - e; uv_buffer_data[35] = 1.0f/3.0f - e;
    uv_buffer_data[36] = 2.0f/4.0f - e; uv_buffer_data[37] = 0.0f/3.0f + e;
    uv_buffer_data[38] = 1.0f/4.0f + e; uv_buffer_data[39] = 0.0f/3.0f + e;

    // Bottom
    uv_buffer_data[40] = 1.0f/4.0f + e; uv_buffer_data[41] = 3.0f/3.0f - e;
    uv_buffer_data[42] = 2.0f/4.0f - e; uv_buffer_data[43] = 3.0f/3.0f - e;
    uv_buffer_data[44] = 2.0f/4.0f - e; uv_buffer_data[45] = 2.0f/3.0f + e;
    uv_buffer_data[46] = 1.0f/4.0f + e; uv_buffer_data[47] = 2.0f/3.0f + e;

    glGenVertexArrays(1, &vertexArrayID); // Create vertex array
    glBindVertexArray(vertexArrayID);
    glGenBuffers(1, &vertexBufferID);// Vertex buffer
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_buffer_data), vertex_buffer_data, GL_STATIC_DRAW);
    glGenBuffers(1, &uvBufferID); // UV buffer
    glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(uv_buffer_data), uv_buffer_data, GL_STATIC_DRAW);
    glGenBuffers(1, &indexBufferID); // Index buffer
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

    programID = LoadShadersFromFile("../DesertJourney/shader/sky.vert", "../DesertJourney/shader/sky.frag"); // Load skybox shaders
    if (programID == 0) {
        std::cerr << "Failed to load skybox shaders." << std::endl;
    }
    mvpMatrixID = glGetUniformLocation(programID, "MVP");
    textureSamplerID = glGetUniformLocation(programID, "textureSampler");//handler for mvp and texture sampler
    textureID = LoadTextureTileBox("../DesertJourney/assets/textures/DesertSky.png");//load texture
    glBindVertexArray(0);// Unbind array
}
void Sky::render(glm::mat4 projectionMatrix, glm::mat4 viewMatrix, glm::vec3 cameraPosition) {
    (void)cameraPosition; // The view matrix is used to keep the sky centred on the camera.
    glDepthFunc(GL_LEQUAL); //no depth, fixes buildings not renderind
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glUseProgram(programID);

    glm::mat4 skyView = glm::mat4(glm::mat3(viewMatrix));
    glm::mat4 modelMatrix = glm::scale(glm::mat4(1.0f), scale); // sky stays centred for camera
    glm::mat4 mvp = projectionMatrix * skyView * modelMatrix; //= 1 matrix
    glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);// send to shader 

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glUniform1i(textureSamplerID, 0);

    glBindVertexArray(vertexArrayID);
    glEnableVertexAttribArray(0);//vertex positions vec3
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
    glEnableVertexAttribArray(2); // uv cordinates vec2
    glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, (void*)0);//draw skybox

    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(2);//disabel arrays
    glBindVertexArray(0);
    glDepthMask(GL_TRUE);// turn depth back to normal for grass and building
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
}

void Sky::cleanup() {
    glDeleteTextures(1, &textureID);
    glDeleteBuffers(1, &vertexBufferID);
    glDeleteBuffers(1, &indexBufferID);
    glDeleteBuffers(1, &uvBufferID);
    glDeleteVertexArrays(1, &vertexArrayID);
    glDeleteProgram(programID);
}

struct Sand {

	static const int gridSize = 64;// quads per side
	float chunkSize = 64.0f; // m per side
	std::vector<GLfloat> vertex_buffer_data; // flat, height from sand.vert
	std::vector<GLuint> index_buffer_data;


    float uvScale = 0.25; //texture repeats every 4 

	GLuint vertexArrayID = 0;
	GLuint vertexBufferID = 0;
	GLuint indexBufferID = 0;
    GLuint textureID = 0;
	GLuint programID = 0;
    GLuint mvpMatrixID = 0;
	GLuint textureSamplerID = 0;
	GLuint uvScaleID = 0;
	GLuint sunDirectionID = 0;
	GLuint sunIntensityID = 0;
	GLuint ambientLightID = 0;
	GLuint lightSpaceMatrixID = 0;
	GLuint shadowMapID = 0;
	GLuint cameraPositionID;
	GLuint fogColorID;
	GLuint fogStartID;
	GLuint fogEndID;
	GLuint dustHeightID = 0;
	GLuint chunkOffsetID = 0; //id for where to render chunk
	GLuint poolCentreID = 0;
	GLuint poolRadiusID = 0;
	GLuint poolLevelID = 0;
	GLuint poolShoreID = 0;

    void initialize(const char *texturePath) {
		//build grid 
		float step = chunkSize / gridSize;
		for (int j = 0; j <= gridSize; j++) {
			for (int i = 0; i <= gridSize; i++) {
				vertex_buffer_data.push_back(i * step); // x
				vertex_buffer_data.push_back(0.0f);// y (shader)
				vertex_buffer_data.push_back(j * step); // z
				}
			}
			// 2 triangles per grid
			for (int j = 0; j < gridSize; j++) {
				for (int i = 0; i < gridSize; i++) {
					GLuint v00 = j * (gridSize + 1) + i;//this
					GLuint v10 = v00 + 1; 
					GLuint v01 = v00 + (gridSize + 1);
					GLuint v11 = v01 + 1;// diagonal
					index_buffer_data.push_back(v00); index_buffer_data.push_back(v01); index_buffer_data.push_back(v10);
					index_buffer_data.push_back(v10); index_buffer_data.push_back(v01); index_buffer_data.push_back(v11);
				}
			}
        glGenVertexArrays(1, &vertexArrayID);
        glBindVertexArray(vertexArrayID);

        glGenBuffers(1, &vertexBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glBufferData(GL_ARRAY_BUFFER, vertex_buffer_data.size() * sizeof(GLfloat), vertex_buffer_data.data(), GL_STATIC_DRAW);

		glGenBuffers(1, &indexBufferID);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, index_buffer_data.size() * sizeof(GLuint), index_buffer_data.data(), GL_STATIC_DRAW);
		
		programID = LoadShadersFromFile("../DesertJourney/shader/sand.vert", "../DesertJourney/shader/sand.frag");
        if (programID == 0)
		{
			std::cerr << "Failed to load shaders." << std::endl;
		}
		mvpMatrixID = glGetUniformLocation(programID, "MVP");
        textureSamplerID = glGetUniformLocation(programID, "textureSampler");
		sunDirectionID = glGetUniformLocation(programID, "sunDirection");
		sunIntensityID = glGetUniformLocation(programID, "sunIntensity");
		ambientLightID = glGetUniformLocation(programID, "ambientLight");
        lightSpaceMatrixID = glGetUniformLocation(programID, "lightSpaceMatrix");
	    shadowMapID = glGetUniformLocation(programID, "shadowMap");
		uvScaleID = glGetUniformLocation(programID, "uvScale");
		chunkOffsetID = glGetUniformLocation(programID, "chunkOffset"); //id for where to render chunk
		cameraPositionID = glGetUniformLocation(programID, "cameraPosition");
		fogColorID = glGetUniformLocation(programID, "fogColor");
		fogStartID = glGetUniformLocation(programID, "fogStart");
		fogEndID = glGetUniformLocation(programID, "fogEnd");
		dustHeightID = glGetUniformLocation(programID, "dustHeight");
		poolCentreID = glGetUniformLocation(programID, "poolCentre");
		poolRadiusID = glGetUniformLocation(programID, "poolRadius");
		poolLevelID = glGetUniformLocation(programID, "poolLevel");
		poolShoreID = glGetUniformLocation(programID, "poolShore");
        textureID = LoadTextureTileBox(texturePath);
        glBindVertexArray(0);
	}

	void render(glm::mat4 cameraMatrix, glm::mat4 lightSpaceMatrix, glm::vec2 chunkOrigin) {
		glBindVertexArray(vertexArrayID); 
		glUseProgram(programID);

		glEnableVertexAttribArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

		 glm::mat4 mvp = cameraMatrix; // positions are already in world space
        glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
        glUniform1f(uvScaleID, uvScale);
		glUniform2fv(chunkOffsetID, 1, &chunkOrigin[0]);//wheer to render chunk

		// Sun data
		glUniform3fv(sunDirectionID, 1, &sunDirection[0]);
		glUniform3fv(sunIntensityID, 1, &sunIntensity[0]);
		glUniform3fv(ambientLightID, 1, &ambientLight[0]);

		//shadow data
		glUniformMatrix4fv(lightSpaceMatrixID, 1, GL_FALSE, &lightSpaceMatrix[0][0]);
		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D, shadowDepth);
		glUniform1i(shadowMapID, 2);

		//fog data
		glUniform3fv(cameraPositionID, 1, &eye_center[0]);
		glUniform3fv(fogColorID, 1, &fogColor[0]);
		glUniform1f(fogStartID, fogStart);
		glUniform1f(fogEndID, fogEnd);
		glUniform1f(dustHeightID, dustHeight);

		//Oasis data
		glUniform2fv(poolCentreID, 1, &poolCentre[0]);
		glUniform1f(poolRadiusID, poolRadius);
		glUniform1f(poolLevelID, poolLevel);
		glUniform1f(poolShoreID, poolShore);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glUniform1i(textureSamplerID, 0);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);  
		glDrawElements(GL_TRIANGLES, (GLsizei)index_buffer_data.size(), GL_UNSIGNED_INT, (void*)0); //draw sand chunk

        glDisableVertexAttribArray(0);
        glBindVertexArray(0);
	}

	void cleanup() {
        glDeleteBuffers(1, &vertexBufferID);
        glDeleteVertexArrays(1, &vertexArrayID);   
		glDeleteTextures(1, &textureID);
		glDeleteBuffers(1, &indexBufferID);
        glDeleteProgram(programID);
    }
};

struct Building {
	glm::vec3 position;// Position of the box 
	glm::vec3 scale;// Size of the box in each axis
	float rotationAngle;//turn of axis in degrees
	glm::vec3 rotationAxis;//axis of rotation

	GLfloat vertex_buffer_data[72] = {	// Vertex definition for box
		// Front face
		-1.0f, -1.0f, 1.0f, 
		1.0f, -1.0f, 1.0f, 
		1.0f, 1.0f, 1.0f, 
		-1.0f, 1.0f, 1.0f, 
		
		// Back face 
		1.0f, -1.0f, -1.0f, 
		-1.0f, -1.0f, -1.0f, 
		-1.0f, 1.0f, -1.0f, 
		1.0f, 1.0f, -1.0f,
		
		// Left face
		-1.0f, -1.0f, -1.0f, 
		-1.0f, -1.0f, 1.0f, 
		-1.0f, 1.0f, 1.0f, 
		-1.0f, 1.0f, -1.0f, 

		// Right face 
		1.0f, -1.0f, 1.0f, 
		1.0f, -1.0f, -1.0f, 
		1.0f, 1.0f, -1.0f, 
		1.0f, 1.0f, 1.0f,

		// Top face
		-1.0f, 1.0f, 1.0f, 
		1.0f, 1.0f, 1.0f, 
		1.0f, 1.0f, -1.0f, 
		-1.0f, 1.0f, -1.0f, 

		// Bottom face
		-1.0f, -1.0f, -1.0f, 
		1.0f, -1.0f, -1.0f, 
		1.0f, -1.0f, 1.0f, 
		-1.0f, -1.0f, 1.0f, 
	};

	GLuint index_buffer_data[36] = {		// 12 triangle faces of a box
		0, 1, 2, 	
		0, 2, 3, 
		
		4, 5, 6, 
		4, 6, 7, 

		8, 9, 10, 
		8, 10, 11, 

		12, 13, 14, 
		12, 14, 15, 

		16, 17, 18, 
		16, 18, 19, 

		20, 21, 22, 
		20, 22, 23, 
	};


    //Define UV buffer data
    // ---------------------------
	GLfloat uv_buffer_data[48] = {
		// Front
		0.0f, 1.0f,
		1.0f, 1.0f,
		1.0f, 0.0f,
		0.0f, 0.0f,
		// Back
		0.0f, 1.0f,
		1.0f, 1.0f,
		1.0f, 0.0f,
		0.0f, 0.0f,
		// Left
		0.0f, 1.0f,
		1.0f, 1.0f,
		1.0f, 0.0f,
		0.0f, 0.0f,
		// Right
		0.0f, 1.0f,
		1.0f, 1.0f,
		1.0f, 0.0f,
		0.0f, 0.0f,
		// Top 
		0.0f, 1.0f,
		1.0f, 1.0f,
		1.0f, 0.0f,
		0.0f, 0.0f,
		// Bottom 
		0.0f, 1.0f,
		1.0f, 1.0f,
		1.0f, 0.0f,
		0.0f, 0.0f,
	};

	GLfloat normal_buffer_data[72]; // filled in initialize
    // ---------------------------
    
	// OpenGL buffers
	GLuint vertexArrayID; 
	GLuint vertexBufferID; 
	GLuint indexBufferID; 
	GLuint uvBufferID;
	GLuint normalBufferID;
	GLuint textureID;

	// Shader variable IDs
	GLuint mvpMatrixID;
	GLuint normalMatrixID;
	GLuint sunDirectionID; 
	GLuint sunIntensityID; 
	GLuint ambientLightID;
	GLuint textureSamplerID;
	GLuint programID;
	GLuint shadowProgramID;
	GLuint depthLightSpaceMatrixID;
	GLuint depthModelMatrixID;
	GLuint modelMatrixID;
	GLuint lightSpaceMatrixID;
	GLuint shadowMapID;

	GLuint cameraPositionID;
	GLuint fogColorID;
	GLuint fogStartID;
	GLuint fogEndID;
	GLuint dustHeightID;
	glm::vec3 emissiveColor = glm::vec3(0.0f); // 0 = normal else glows (beacon)
	GLuint emissiveColorID;
	GLuint skyColorID;
	bool isRune = false; 
	GLuint isRuneID;

	void initialize(glm::vec3 position, glm::vec3 scale, float rotationAngle, glm::vec3 rotationAxis, GLuint textureID, GLuint programID, GLuint shadowProgramID) {	// Define scale of the building geometry
		this->position = position;
		//floating building edges fix
		float r = glm::max(scale.x, scale.z); 
		float ground = duneHeight(position.x, position.z);
		ground = glm::min(ground, duneHeight(position.x + r, position.z + r)); //min at each cornerr
		ground = glm::min(ground, duneHeight(position.x + r, position.z - r));
		ground = glm::min(ground, duneHeight(position.x - r, position.z + r));
		ground = glm::min(ground, duneHeight(position.x - r, position.z - r)); 
		this->position.y += ground - 0.3f; //-30cm to ensure no floating across all corners
		this->scale = scale;
		this->rotationAngle = rotationAngle;
		this->rotationAxis = rotationAxis;
		this->textureID = textureID; //added for differnt building textures
		this->programID = programID; //load once
		this->shadowProgramID = shadowProgramID;
		
		for (int i = 0; i < 72; i += 12) { //getting normals for boxes
			glm::vec3 v0(vertex_buffer_data[i],     vertex_buffer_data[i + 1], vertex_buffer_data[i + 2]);
			glm::vec3 v1(vertex_buffer_data[i + 3], vertex_buffer_data[i + 4], vertex_buffer_data[i + 5]);
			glm::vec3 v2(vertex_buffer_data[i + 6], vertex_buffer_data[i + 7], vertex_buffer_data[i + 8]);
			glm::vec3 n = glm::normalize(glm::cross(v1 - v0, v2 - v0));
			// print check to see if function works
			//printf("Normal vertices %d, %d, %d=(%f, %f, %f)\n", i/3, (i+3)/3, (i+6)/3,n.x, n.y, n.z);
			for (int j = 0; j < 4; j++) {
				normal_buffer_data[i + 3 * j]     = n.x;
				normal_buffer_data[i + 3 * j + 1] = n.y;
				normal_buffer_data[i + 3 * j + 2] = n.z;
			}
		}

		// Create a vertex array object
		glGenVertexArrays(1, &vertexArrayID);
		glBindVertexArray(vertexArrayID);

		
		for (int face = 0; face < 6; ++face) { //top and bot sized by x and z (not y)
			float repeatU = (face < 2 || face >= 4 ? scale.x : scale.z) * 0.5f; //makes textures loop so its not stretched
			float repeatV = (face < 4 ? scale.y : scale.z) * 0.5f;
			for (int i = face * 4; i < face * 4 + 4; ++i) {
				uv_buffer_data[2 * i]     *= repeatU;
				uv_buffer_data[2 * i + 1] *= repeatV;
			}
		}

		// Create a vertex buffer object to store the vertex data		
		glGenBuffers(1, &vertexBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_buffer_data), vertex_buffer_data, GL_STATIC_DRAW);

		// TODO: Create a vertex buffer object to store the UV data
		// --------------------------------------------------------
		glGenBuffers(1, &uvBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
		glBufferData(GL_ARRAY_BUFFER, sizeof(uv_buffer_data), uv_buffer_data,GL_STATIC_DRAW);
        // --------------------------------------------------------

		//Vertex buffer for normals
		glGenBuffers(1, &normalBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
		glBufferData(GL_ARRAY_BUFFER, sizeof(normal_buffer_data), normal_buffer_data, GL_STATIC_DRAW);

		// Create an index buffer object to store the index data that defines triangle faces
		glGenBuffers(1, &indexBufferID);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

		// Get a handle for our "MVP" uniform
		mvpMatrixID = glGetUniformLocation(programID, "MVP");

		// Get a handle for our "textureSampler" uniform
		textureSamplerID = glGetUniformLocation(programID,"textureSampler");

		normalMatrixID = glGetUniformLocation(programID, "normalMatrix");
		//light
		sunDirectionID = glGetUniformLocation(programID, "sunDirection");
		sunIntensityID = glGetUniformLocation(programID, "sunIntensity");
		ambientLightID = glGetUniformLocation(programID, "ambientLight");
		//shadow
		depthLightSpaceMatrixID = glGetUniformLocation(shadowProgramID, "lightSpaceMatrix"); 
		depthModelMatrixID = glGetUniformLocation(shadowProgramID, "model");
		modelMatrixID = glGetUniformLocation(programID, "model");
		lightSpaceMatrixID = glGetUniformLocation(programID, "lightSpaceMatrix");
		shadowMapID = glGetUniformLocation(programID, "shadowMap");

		cameraPositionID = glGetUniformLocation(programID, "cameraPosition");
		fogColorID = glGetUniformLocation(programID, "fogColor");
		fogStartID = glGetUniformLocation(programID, "fogStart");
		fogEndID = glGetUniformLocation(programID, "fogEnd");
		dustHeightID = glGetUniformLocation(programID, "dustHeight");
		emissiveColorID = glGetUniformLocation(programID, "emissiveColor");
		skyColorID = glGetUniformLocation(programID, "skyColor");
		isRuneID = glGetUniformLocation(programID, "isRune");
	}

	glm::mat4 getModelMatrix() { //builds model matrix based on position, rotation, and scale
	glm::mat4 modelMatrix = glm::mat4(1.0f);
	modelMatrix = glm::translate(modelMatrix, position);
	modelMatrix = glm::rotate(modelMatrix, glm::radians(rotationAngle), rotationAxis);
	modelMatrix = glm::scale(modelMatrix, scale);
	return modelMatrix;
	}

	void renderDepth(glm::mat4 lightSpaceMatrix) { //gets depth from lights POV
		glUseProgram(shadowProgramID); //depth only shader
		glBindVertexArray(vertexArrayID);
		glEnableVertexAttribArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);

		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
		glm::mat4 model = getModelMatrix(); //for vert 
		glUniformMatrix4fv(depthLightSpaceMatrixID, 1, GL_FALSE, &lightSpaceMatrix[0][0]); //projection matrix
		glUniformMatrix4fv(depthModelMatrixID, 1, GL_FALSE, &model[0][0]);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
		glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0); //draw indices for boxes
		glDisableVertexAttribArray(0);
		glBindVertexArray(0);
	}

	void render(glm::mat4 cameraMatrix, glm::mat4 lightSpaceMatrix) {
		glBindVertexArray(vertexArrayID); //binding for sky and grass
		glUseProgram(programID);

		glEnableVertexAttribArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

		glEnableVertexAttribArray(1);
		glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);

		glEnableVertexAttribArray(2);
		glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, 0);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

		// TODO: Model transform 
		// -----------------------
        glm::mat4 modelMatrix = glm::mat4(1.0f);    
		modelMatrix = glm::translate(modelMatrix, position);//positioning box
		modelMatrix = glm::rotate(modelMatrix, glm::radians(rotationAngle), rotationAxis); //rotating box
        // Scale the box along each axis to make it look like a building
		modelMatrix = glm::scale(modelMatrix, scale);
        // -----------------------

		// Set model-view-projection matrix
		glm::mat4 mvp = cameraMatrix * modelMatrix;
		glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);

		// Normal matrix 
		// perpendicular to faces after rotation & scale
		glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(modelMatrix)));
		glUniformMatrix3fv(normalMatrixID, 1, GL_FALSE, &normalMatrix[0][0]);

		//Sun data
		glUniform3fv(sunDirectionID, 1, &sunDirection[0]);
		glUniform3fv(sunIntensityID, 1, &sunIntensity[0]);
		glUniform3fv(ambientLightID, 1, &ambientLight[0]);

		glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);

		//fog data
		glUniform3fv(cameraPositionID, 1, &eye_center[0]);
		glUniform3fv(fogColorID, 1, &fogColor[0]);
		glUniform1f(fogStartID, fogStart);
		glUniform1f(fogEndID, fogEnd);
		glUniform1f(dustHeightID, dustHeight);
		glUniform3fv(emissiveColorID, 1, &emissiveColor[0]); // 0 for normal
		glUniform1i(isRuneID, isRune ? 1 : 0); 
		glUniform3fv(skyColorID, 1, &skyColor[0]);

		//shadow data
		glUniformMatrix4fv(lightSpaceMatrixID, 1, GL_FALSE, &lightSpaceMatrix[0][0]);
		glActiveTexture(GL_TEXTURE2);
	    glBindTexture(GL_TEXTURE_2D, shadowDepth);
		glUniform1i(shadowMapID, 2);

		// TODO: Enable UV buffer and texture sampler
		// ------------------------------------------
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, textureID);
		glUniform1i(textureSamplerID, 0);
        // ------------------------------------------

		// Draw the box
		glDrawElements(
			GL_TRIANGLES,      // mode
			36,    			   // number of indices
			GL_UNSIGNED_INT,   // type
			(void*)0           // element array buffer offset
		);

		glDisableVertexAttribArray(0);
		glDisableVertexAttribArray(1);
        glDisableVertexAttribArray(2);

		glBindVertexArray(0);
	}

	void cleanup() {
		glDeleteBuffers(1, &vertexBufferID);
		glDeleteBuffers(1, &indexBufferID);
		glDeleteVertexArrays(1, &vertexArrayID);
		glDeleteBuffers(1, &uvBufferID);
		glDeleteBuffers(1, &normalBufferID);
	}
}; 

struct Model { //model data
	std::vector<GLfloat> positions, normals, uvData;
	GLsizei vertexCount = 0;
	GLuint vertexArrayID;
	GLuint vertexBufferID;
	GLuint normalBufferID; //buffers & textures
	GLuint uvBufferID;
	GLuint textureModel;

	//shader IDs (once)
	GLuint programID;
	GLuint shadowProgramID;
	GLuint mvpMatrixID;
	GLuint normalMatrixID;
	GLuint modelMatrixID;
	GLuint textureSamplerID;
	GLuint sunDirectionID;
	GLuint sunIntensityID;
	GLuint ambientLightID;
	GLuint lightSpaceMatrixID;
	GLuint shadowMapID;
	GLuint depthLightSpaceMatrixID;
	GLuint depthModelMatrixID;

	GLuint cameraPositionID;
	GLuint fogColorID;
	GLuint fogStartID;
	GLuint fogEndID;
	GLuint dustHeightID;
	GLuint emissiveColorID;

	bool useAlpha = false;//true for tree
	//load file
	bool load(const std::string& path, const char* texturePath, float longSide, glm::vec3 floorPos, GLuint programID, GLuint shadowProgramID, bool useAlpha = false) {	std::ifstream file(path);
		std::vector<glm::vec3> OBJVerts;
		std::vector<glm::vec2> OBJUvs;
		std::vector<int> triangleVertIndices, triangleUvIndices;
		std::string line;
		while (std::getline(file, line)) { //each line = triangle
			std::istringstream l(line);
			std::string type;
			l >> type; // type of data = (v, vt, f)
			if (type == "v") {
				glm::vec3 v;
				l >> v.x >> v.y >> v.z;
				OBJVerts.push_back(v);
			}
			else if (type =="vt") {
				glm::vec2 t;
				l >> t.x >> t.y;
				OBJUvs.push_back(t);
			}
			else if (type == "f") {
				int c[4], t[4], n = 0;
				std::string token;
				while (n < 4 && l >> token) {
					c[n] = std::stoi(token) - 1;
					t[n] = std::stoi(token.substr(token.find('/') + 1)) - 1;// texture coordinate
					n++;
				}
				triangleVertIndices.push_back(c[0]);
				triangleVertIndices.push_back(c[1]);
				triangleVertIndices.push_back(c[2]);
				triangleUvIndices.push_back(t[0]);
				triangleUvIndices.push_back(t[1]);
				triangleUvIndices.push_back(t[2]);
				if (n == 4) {    // 2 triangles per quad
					triangleVertIndices.push_back(c[0]);
					triangleVertIndices.push_back(c[2]);
					triangleVertIndices.push_back(c[3]);
					triangleUvIndices.push_back(t[0]);
					triangleUvIndices.push_back(t[2]);
					triangleUvIndices.push_back(t[3]);
				}
			}
		}
		if (OBJVerts.empty() || OBJUvs.empty()) { //new: OBJ needs vertices and UVs (v/vt)
			std::cerr << "OBJ missing vertices or UVs: " << path << std::endl;
			return false;
		}
		glm::vec3 cMin = OBJVerts[0], cMax = OBJVerts[0]; //for scaling
		for (size_t i = 0; i <OBJVerts.size(); i++) {
			cMin = glm::min(cMin, OBJVerts[i]);
			cMax = glm::max(cMax, OBJVerts[i]);
		}
		glm::vec3 size = cMax - cMin;
		float scale = 1.0f;// 0 longSide
		glm::vec3 centre(0.0f);
		if (longSide > 0.0f) {// fit to size and centre
			scale = longSide/std::max(size.x,std::max(size.y, size.z));
			centre = glm::vec3((cMin.x + cMax.x)/2.0f, cMin.y, (cMin.z+ cMax.z)/2.0f);
		}
for (size_t i= 0; i < triangleVertIndices.size(); i += 3) { //buffers
			glm::vec3 p[3];
			for (int j = 0; j < 3; j++) {
				p[j] = (OBJVerts[triangleVertIndices[i+j]] - centre) * scale + floorPos;
			}
			glm::vec3 n = glm::normalize(glm::cross(p[1] - p[0], p[2] - p[0])); //normal for triangles
			for (int k = 0; k < 3; k++) {
				positions.push_back(p[k].x); positions.push_back(p[k].y); positions.push_back(p[k].z);
				normals.push_back(n.x); normals.push_back(n.y); normals.push_back(n.z);
				glm::vec2 t = OBJUvs[triangleUvIndices[i + k]];
				uvData.push_back(t.x);
				uvData.push_back(1.0f - t.y);
			}
		}
		vertexCount = (GLsizei)(positions.size()/3);
		std::cout << "Model triangles: " << vertexCount/3 << std::endl;

		glGenVertexArrays(1, &vertexArrayID); //creates vertex array
		glBindVertexArray(vertexArrayID);
		// buffer stores vertex data
		glGenBuffers(1, &vertexBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glBufferData(GL_ARRAY_BUFFER, positions.size() * sizeof(GLfloat), positions.data(), GL_STATIC_DRAW);
		//buffer stores normals
		glGenBuffers(1, &normalBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
		glBufferData(GL_ARRAY_BUFFER, normals.size() * sizeof(GLfloat), normals.data(), GL_STATIC_DRAW);
		// buffer stores coordinates
		glGenBuffers(1, &uvBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
		glBufferData(GL_ARRAY_BUFFER, uvData.size() * sizeof(GLfloat), uvData.data(), GL_STATIC_DRAW);
		textureModel = LoadTextureTileBox(texturePath); //load model 
		// Shared
		this->programID = programID;
		this->shadowProgramID = shadowProgramID;
		this->useAlpha = useAlpha;
		textureModel = useAlpha ? LoadTextureAlpha(texturePath) : LoadTextureTileBox(texturePath);

		// Get once
		mvpMatrixID = glGetUniformLocation(programID, "MVP");
		normalMatrixID = glGetUniformLocation(programID, "normalMatrix");
		modelMatrixID = glGetUniformLocation(programID, "model");
		textureSamplerID = glGetUniformLocation(programID, "textureSampler");
		sunDirectionID = glGetUniformLocation(programID, "sunDirection");
		sunIntensityID = glGetUniformLocation(programID, "sunIntensity");
		ambientLightID = glGetUniformLocation(programID, "ambientLight");
		lightSpaceMatrixID = glGetUniformLocation(programID, "lightSpaceMatrix");
		shadowMapID = glGetUniformLocation(programID, "shadowMap");
		depthLightSpaceMatrixID = glGetUniformLocation(shadowProgramID, "lightSpaceMatrix");
		depthModelMatrixID = glGetUniformLocation(shadowProgramID, "model");
		cameraPositionID = glGetUniformLocation(programID, "cameraPosition");
		fogColorID = glGetUniformLocation(programID, "fogColor");
		fogStartID = glGetUniformLocation(programID, "fogStart");
		fogEndID = glGetUniformLocation(programID, "fogEnd");
		dustHeightID = glGetUniformLocation(programID, "dustHeight"); 
		emissiveColorID = glGetUniformLocation(programID, "emissiveColor");
		glBindVertexArray(0);
		return true;
	}

	void renderDepth(glm::mat4 lightSpaceMatrix, glm::mat4 modelMatrix) { //gets depth from light source
		glUseProgram(shadowProgramID); //depth only shader
		glBindVertexArray(vertexArrayID);
		glEnableVertexAttribArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
		glUniformMatrix4fv(depthLightSpaceMatrixID, 1, GL_FALSE, &lightSpaceMatrix[0][0]);//proj matrix
		glUniformMatrix4fv(depthModelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);
		glDrawArrays(GL_TRIANGLES, 0, vertexCount);
		glDisableVertexAttribArray(0);
		glBindVertexArray(0);
	}

	void render(glm::mat4 cameraMatrix, glm::mat4 lightSpaceMatrix, glm::mat4 modelMatrix) {
		glUseProgram(programID);
		glBindVertexArray(vertexArrayID);

		glEnableVertexAttribArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

		glEnableVertexAttribArray(1); //normals
		glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);

		glEnableVertexAttribArray(2); //uvs
		glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, 0);
		glm::mat4 mvp = cameraMatrix * modelMatrix;
		glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(modelMatrix))); // same as building
		glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
		glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);
		glUniformMatrix3fv(normalMatrixID, 1, GL_FALSE, &normalMatrix[0][0]);
	
		//Sun data
		glUniform3fv(sunDirectionID, 1, &sunDirection[0]);
		glUniform3fv(sunIntensityID, 1, &sunIntensity[0]);
		glUniform3fv(ambientLightID, 1, &ambientLight[0]);

		//fog data
		glUniform3fv(cameraPositionID, 1, &eye_center[0]);
		glUniform3fv(fogColorID, 1, &fogColor[0]);
		glUniform1f(fogStartID, fogStart);
		glUniform1f(fogEndID, fogEnd);
		glUniform1f(dustHeightID, dustHeight);
		glm::vec3 noGlow(0.0f);
		glUniform3fv(emissiveColorID, 1, &noGlow[0]); //models dont glow (beacon is building)

		//shadow data
		glUniformMatrix4fv(lightSpaceMatrixID, 1, GL_FALSE, &lightSpaceMatrix[0][0]);
		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D, shadowDepth);
		glUniform1i(shadowMapID, 2);

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, textureModel);
		glUniform1i(textureSamplerID, 0);
		
		if (useAlpha) glDisable(GL_CULL_FACE);
		glDrawArrays(GL_TRIANGLES, 0, vertexCount);
		if (useAlpha) glEnable(GL_CULL_FACE);

		glDisableVertexAttribArray(0);
		glDisableVertexAttribArray(1);
		glDisableVertexAttribArray(2);
		glBindVertexArray(0);
	}

	void cleanup() {
		glDeleteBuffers(1, &vertexBufferID);
		glDeleteBuffers(1, &normalBufferID);
		glDeleteBuffers(1, &uvBufferID);
		glDeleteTextures(1, &textureModel);
		glDeleteVertexArrays(1, &vertexArrayID);
	}
};

struct ModelInstance { 
	glm::vec3 position;
	float rotationAngle;
	float scale;

	glm::mat4 getModelMatrix() {
		glm::mat4 modelMatrix = glm::mat4(1.0f);
		modelMatrix = glm::translate(modelMatrix, position);
		modelMatrix = glm::rotate(modelMatrix, glm::radians(rotationAngle), glm::vec3(0, 1, 0));
		modelMatrix = glm::scale(modelMatrix, glm::vec3(scale));
		return modelMatrix;
	}
};

struct Pool { 
	static const int segments = 48; //smooth
	std::vector<GLfloat> vertex_buffer_data;
	GLuint vertexArrayID = 0;
	GLuint vertexBufferID = 0;
	GLuint programID = 0;
	GLuint mvpMatrixID;
	GLuint cameraPositionID;
	GLuint skyColorID;
	GLuint fogColorID;
	GLuint fogStartID;
	GLuint fogEndID;
	GLuint dustHeightID;

	void initialize() {
		float r = poolRadius + poolShore * 0.5f;
		glm::vec3 centre(poolCentre.x, poolLevel, poolCentre.y);
		for (int i = 0; i < segments; i++) { 
			float a0 = 2.0f * M_PI * i / segments;
			float a1 = 2.0f * M_PI * (i + 1) / segments;
			glm::vec3 p0 = centre + glm::vec3(cos(a0) * r, 0.0f, sin(a0) * r);
			glm::vec3 p1 = centre + glm::vec3(cos(a1) * r, 0.0f, sin(a1) * r);
			glm::vec3 tri[3] = {centre, p1, p0};
			for (int k = 0; k < 3; k++) {
				vertex_buffer_data.push_back(tri[k].x);
				vertex_buffer_data.push_back(tri[k].y);
				vertex_buffer_data.push_back(tri[k].z);
			}
		}
		glGenVertexArrays(1, &vertexArrayID);
		glBindVertexArray(vertexArrayID);
		glGenBuffers(1, &vertexBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glBufferData(GL_ARRAY_BUFFER, vertex_buffer_data.size() * sizeof(GLfloat), vertex_buffer_data.data(), GL_STATIC_DRAW);
		programID = LoadShadersFromFile("../DesertJourney/shader/water.vert", "../DesertJourney/shader/water.frag");
		if (programID == 0) {
			std::cerr << "Failed to load water shaders." << std::endl;
		}
		mvpMatrixID = glGetUniformLocation(programID, "MVP");
		cameraPositionID = glGetUniformLocation(programID, "cameraPosition");
		skyColorID = glGetUniformLocation(programID, "skyColor");
		fogColorID = glGetUniformLocation(programID, "fogColor");
		fogStartID = glGetUniformLocation(programID, "fogStart");
		fogEndID = glGetUniformLocation(programID, "fogEnd");
		dustHeightID = glGetUniformLocation(programID, "dustHeight");
		glBindVertexArray(0);
	}

	void render(glm::mat4 cameraMatrix) {
		glUseProgram(programID);
		glBindVertexArray(vertexArrayID);
		glEnableVertexAttribArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
		glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &cameraMatrix[0][0]);
		glUniform3fv(cameraPositionID, 1, &eye_center[0]);
		glUniform3fv(skyColorID, 1, &skyColor[0]);
		glUniform3fv(fogColorID, 1, &fogColor[0]);
		glUniform1f(fogStartID, fogStart);
		glUniform1f(fogEndID, fogEnd);
		glUniform1f(dustHeightID, dustHeight);
		glDrawArrays(GL_TRIANGLES, 0, segments * 3);
		glDisableVertexAttribArray(0);
		glBindVertexArray(0);
	}

	void cleanup() {
		glDeleteBuffers(1, &vertexBufferID);
		glDeleteVertexArrays(1, &vertexArrayID);
		glDeleteProgram(programID);
	}
};

struct Screen { //full screen, finished scene is drawn on

	GLfloat vertex_buffer_data[12] = { //covers full screen
		-1.0f, -1.0f,
		 1.0f, -1.0f,
		 1.0f,  1.0f,
		-1.0f, -1.0f,
		 1.0f,  1.0f,
		-1.0f,  1.0f,
	};

	GLfloat uv_buffer_data[12] = {
		0.0f, 0.0f,
		1.0f, 0.0f,
		1.0f, 1.0f,
		0.0f, 0.0f,
		1.0f, 1.0f,
		0.0f, 1.0f,
	};

	GLuint vertexArrayID = 0;
	GLuint vertexBufferID = 0;
	GLuint uvBufferID = 0;
	GLuint programID = 0;
	GLuint sceneTextureID = 0;
	GLuint bloomTextureID = 0;
	GLuint thresholdID = 0;
	GLuint bloomStrengthID = 0;
	GLuint horizontalID = 0;
	GLuint ambientTextureID = 0;
	GLuint occlusionTextureID = 0;
	GLuint occlusionStrengthID = 0;
	GLuint showOcclusionID = 0;
	GLuint rayTextureID = 0;
	GLuint rayOnID = 0;
	GLuint rayBlendID = 0;
	int horizontal = 0;//blur direction 1 = left-right

	void initialize(const char *fragmentShaderPath) {
		glGenVertexArrays(1, &vertexArrayID); //create array
		glBindVertexArray(vertexArrayID);
		glGenBuffers(1, &vertexBufferID); //buffer
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_buffer_data), vertex_buffer_data, GL_STATIC_DRAW);
		glGenBuffers(1, &uvBufferID); //UV buffer
		glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
		glBufferData(GL_ARRAY_BUFFER, sizeof(uv_buffer_data), uv_buffer_data, GL_STATIC_DRAW);

		programID = LoadShadersFromFile("../DesertJourney/shader/post.vert", fragmentShaderPath);
		if (programID == 0) {
			std::cerr << "Failed to load post processing shaders." << std::endl;
		}
		sceneTextureID = glGetUniformLocation(programID, "sceneTexture");
		bloomTextureID = glGetUniformLocation(programID, "bloomTexture");
		thresholdID = glGetUniformLocation(programID, "threshold");
		bloomStrengthID = glGetUniformLocation(programID, "bloomStrength");
		horizontalID = glGetUniformLocation(programID, "horizontal");
		ambientTextureID = glGetUniformLocation(programID, "ambientTexture");
		occlusionTextureID = glGetUniformLocation(programID, "occlusionTexture");
		occlusionStrengthID = glGetUniformLocation(programID, "occlusionStrength");
		showOcclusionID = glGetUniformLocation(programID, "showOcclusion");
		rayTextureID = glGetUniformLocation(programID, "rayTexture");
		rayOnID = glGetUniformLocation(programID, "rayOn");
		rayBlendID = glGetUniformLocation(programID, "rayBlend");
		glBindVertexArray(0);
	}

		void render(GLuint sceneTexture, GLuint bloomTexture = 0, GLuint ambientTexture = 0, GLuint occlusionTexture = 0) {
		glDisable(GL_DEPTH_TEST); // flat square, no depth needed
		glUseProgram(programID);
		glBindVertexArray(vertexArrayID);
		glEnableVertexAttribArray(0); //screen pos vec2
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);
		glEnableVertexAttribArray(2); // uv coords vec2
		glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);
		glActiveTexture(GL_TEXTURE0); //rendered scene
		glBindTexture(GL_TEXTURE_2D, sceneTexture);
		glUniform1i(sceneTextureID, 0);
		if (bloomTexture != 0) { 
			glActiveTexture(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_2D, bloomTexture);
			glUniform1i(bloomTextureID, 1);
		}
		if (ambientTexture != 0) { //for AO
			glActiveTexture(GL_TEXTURE3);
			glBindTexture(GL_TEXTURE_2D, ambientTexture);
			glUniform1i(ambientTextureID, 3);
		}
		if (occlusionTexture != 0) { //AO blur
			glActiveTexture(GL_TEXTURE4);
			glBindTexture(GL_TEXTURE_2D, occlusionTexture);
			glUniform1i(occlusionTextureID, 4);
		}
		if (rayOn) {
			glActiveTexture(GL_TEXTURE5); //RT results
			glBindTexture(GL_TEXTURE_2D, rayTexture);
			glUniform1i(rayTextureID, 5);

		}
		glUniform1i(rayOnID, rayOn ? 1 : 0);//G
		glUniform1f(rayBlendID, rayBlend); //x & z
		glUniform1f(thresholdID, bloomThreshold);// bright.frag
		glUniform1f(bloomStrengthID, bloomOn ? bloomStrength : 0.0f); // post.frag
		glUniform1i(horizontalID, horizontal); // blur.frag
		glUniform1f(occlusionStrengthID, occlusionOn ? occlusionStrength : 0.0f); //post.frag (off)
		glUniform1i(showOcclusionID, occlusionOnly ? 1 : 0);//toggle I

		glDrawArrays(GL_TRIANGLES, 0, 6); // draw 
		glDisableVertexAttribArray(0);
		glDisableVertexAttribArray(2);
		glBindVertexArray(0);
		glEnable(GL_DEPTH_TEST); //turn depth back on
	}

	void cleanup() {
		glDeleteBuffers(1, &vertexBufferID);
		glDeleteBuffers(1, &uvBufferID);
		glDeleteVertexArrays(1, &vertexArrayID);
		glDeleteProgram(programID);
		glDeleteTextures(1, &rayTexture);
	}
};

// runs AO pass, runs shader on every frame
struct AmbientOcclusion {
	Screen quad;
	std::vector<glm::vec3> kernel; //test directions (16)
	GLuint noiseTexture = 0;//random directions
	GLuint depthTextureID;
	GLuint normalTextureID;
	GLuint noiseTextureID;
	GLuint kernelID;
	GLuint projectionID;
	GLuint inverseProjectionID;
	GLuint viewID;
	GLuint noiseScaleID;
	GLuint radiusID;
	GLuint biasID;

	void initialize() {
		quad.initialize("../DesertJourney/shader/ambientOcclusion.frag"); //shader
		srand(7); //fixed seed = same kernel
		for (int i = 0; i < 16; i++) { //kernel
			glm::vec3 s(rand()/(float)RAND_MAX * 2.0f - 1.0f, rand()/(float)RAND_MAX * 2.0f - 1.0f, rand()/(float)RAND_MAX);
			s = glm::normalize(s) * (rand()/(float)RAND_MAX); //length
			float scale = (float)i/16.0f;
			s *= glm::mix(0.1f, 1.0f, scale * scale);// more near surface
			kernel.push_back(s);
		}
		std::vector<glm::vec3> noise; //rotations around normal (z = 0) (for blur & fix stripe issue)
		for (int i = 0; i < 16; i++) {
			noise.push_back(glm::vec3(rand()/(float)RAND_MAX * 2.0f - 1.0f, rand()/(float)RAND_MAX * 2.0f - 1.0f, 0.0f));
		}
		glGenTextures(1, &noiseTexture);
		glBindTexture(GL_TEXTURE_2D, noiseTexture);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, 4, 4, 0, GL_RGB, GL_FLOAT, &noise[0]);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		GLuint p = quad.programID;
		depthTextureID = glGetUniformLocation(p, "depthTexture");
		normalTextureID = glGetUniformLocation(p, "normalTexture");
		noiseTextureID = glGetUniformLocation(p, "noiseTexture");
		kernelID = glGetUniformLocation(p, "kernel");
		projectionID = glGetUniformLocation(p, "projection");
		inverseProjectionID = glGetUniformLocation(p, "inverseProjection");
		viewID = glGetUniformLocation(p, "view");
		noiseScaleID = glGetUniformLocation(p, "noiseScale");
		radiusID = glGetUniformLocation(p, "radius");
		biasID = glGetUniformLocation(p, "bias");
	}

	void render(glm::mat4 projectionMatrix, glm::mat4 viewMatrix) { //runs frames
		glDisable(GL_DEPTH_TEST);
		glUseProgram(quad.programID);
		glm::mat4 inverseProjection = glm::inverse(projectionMatrix);//rebuild using depths
		glm::vec2 noiseScale(occlusionWidth/4.0f, occlusionHeight/4.0f);//how much to use noise on image
		glUniformMatrix4fv(projectionID, 1, GL_FALSE, &projectionMatrix[0][0]);
		glUniformMatrix4fv(inverseProjectionID, 1, GL_FALSE, &inverseProjection[0][0]);
		glUniformMatrix4fv(viewID, 1, GL_FALSE, &viewMatrix[0][0]);
		glUniform3fv(kernelID, 16, &kernel[0][0]);//kernell (16directions)
		glUniform2fv(noiseScaleID, 1, &noiseScale[0]);//dome size (half circle)
		glUniform1f(radiusID, occlusionRadius);//for flat
		glUniform1f(biasID, occlusionBias);//flat doesnt darken itslef
		glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, sceneDepth);   glUniform1i(depthTextureID, 0);//dist
		glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, sceneNormal);  glUniform1i(normalTextureID, 1);//face
		glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, noiseTexture); glUniform1i(noiseTextureID, 2);//rotations random
		glBindVertexArray(quad.vertexArrayID); 
		glEnableVertexAttribArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, quad.vertexBufferID);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);
		glEnableVertexAttribArray(2);
		glBindBuffer(GL_ARRAY_BUFFER, quad.uvBufferID);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);
		glDrawArrays(GL_TRIANGLES, 0, 6);
		glDisableVertexAttribArray(0);
		glDisableVertexAttribArray(2);
		glBindVertexArray(0);
		glEnable(GL_DEPTH_TEST);
	}

	void cleanup() {
		glDeleteTextures(1, &noiseTexture);
		quad.cleanup();
	}
};

//seed for the chunks
static unsigned int chunkHash(int chunkX, int chunkZ) {
	return ((unsigned int)chunkX * 73856093u) ^ ((unsigned int)chunkZ * 19349663u);
}

//places 1 BUILDING piece, rotates to right spot 
static void addShrinePiece(std::vector<Building> &ruins, glm::vec3 base, float angle, glm::vec3 local, glm::vec3 half, GLuint texture, GLuint programID, GLuint shadowProgramID) {
	glm::mat4 turn = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0, 1, 0));
	glm::vec3 offset = glm::vec3(turn * glm::vec4(local.x, 0.0f, local.z, 1.0f)); 
	ruins.emplace_back();
	ruins.back().initialize(glm::vec3(base.x + offset.x, 0.0f, base.z + offset.z), half, angle, glm::vec3(0, 1, 0), texture, programID, shadowProgramID);
	ruins.back().position.y = base.y + local.y; 
}

//Ray Tracer
struct Ray {
	glm::vec3 origin;//start
	glm::vec3 direction;//of travel
};

struct Triangle {
	glm::vec3 v0, v1, v2;
	int material;// 0 = diffuse 1 = mirror
};

struct Hit {
	float t;//how far on ray
	glm::vec3 position;
	glm::vec3 normal;
	int material;
};

struct Box {//for RT for ruins
	glm::vec3 boxMin;
	glm::vec3 boxMax;
};

// if ray goes thriugh box
bool hitBox(const Ray &ray, const Box &box, float tMax) {
	glm::vec3 t0 = (box.boxMin - ray.origin)/ray.direction;
	glm::vec3 t1 = (box.boxMax - ray.origin)/ray.direction;
	glm::vec3 tNear = glm::min(t0, t1);
	glm::vec3 tFar = glm::max(t0, t1);
	float enter = glm::max(glm::max(tNear.x, tNear.y), tNear.z);//last entered
	float exit = glm::min(glm::min(tFar.x, tFar.y), tFar.z);//first left
	return enter <= exit && exit > 0.0f && enter < tMax;
}

// which side point is on in/out
bool insideEdge(glm::vec3 a, glm::vec3 b, glm::vec3 P, glm::vec3 N) {
	return glm::dot(N, glm::cross(b - a, P - a)) >= 0;
}

// hit plane & inside all edges
bool intersectTriangle(const Ray &ray, const Triangle &tri, float tMax, float &t) {
	glm::vec3 N = glm::cross(tri.v1 - tri.v0, tri.v2 - tri.v0); //normal
	//parallel= no hit
	float denom = glm::dot(N, ray.direction);
	if (fabs(denom) < 1e-6f) return false;
	// distance is in front of ray & in range
	t = glm::dot(tri.v0 - ray.origin, N)/denom;
	if (t < 1e-4f || t > tMax) return false;
	//inside edges
	glm::vec3 P = ray.origin + t * ray.direction;
	return insideEdge(tri.v0, tri.v1, P, N) && insideEdge(tri.v1, tri.v2, P, N) && insideEdge(tri.v2, tri.v0, P, N);
}

// mirror
bool traceRay(const Ray &ray, const std::vector<Triangle> &triangles, const std::vector<Box> &boxes, float tMax, Hit &hit) {
	bool found = false;
	for (size_t b = 0; b < boxes.size(); b++) {
		if (!hitBox(ray, boxes[b], tMax)) continue;//skip
		for (size_t i = b * 12; i < b * 12 + 12; i++) {//12 triangles per box
			float t;
			if (intersectTriangle(ray, triangles[i], tMax, t)) {
				tMax = t;
				found = true;
				hit.t = t;
				hit.position = ray.origin + t * ray.direction;
				hit.normal = glm::normalize(glm::cross(triangles[i].v1 - triangles[i].v0, triangles[i].v2 - triangles[i].v0));
				hit.material = triangles[i].material;
			}
		}
	}
	return found;//nearest hit
}

// shadows, stops at first hit
bool isOccluded(const Ray &ray, const std::vector<Triangle> &triangles, const std::vector<Box> &boxes, float maxDistance) {
	for (size_t b = 0; b < boxes.size(); b++) {
		if (!hitBox(ray, boxes[b], maxDistance)) continue;//skip
		for (size_t i = b * 12; i < b * 12 + 12; i++) {//12
			float t;
			if (intersectTriangle(ray, triangles[i], maxDistance, t)) return true;
		}
	}
	return false;//no hit
}

//building triangles for ray tracer (3x3)
static void gatherTriangles(std::map<std::pair<int, int>, std::vector<Building>> &chunkCache, int chunkX, int chunkZ, std::vector<Triangle> &triangles, std::vector<Box> &boxes) {
	triangles.clear();
	boxes.clear();
	for (auto &chunk : chunkCache) {
		if (abs(chunk.first.first - chunkX) > 1 || abs(chunk.first.second - chunkZ) > 1) continue; //too far
		for (Building &ruin : chunk.second) {
			glm::mat4 model = ruin.getModelMatrix();
			Box box;
			box.boxMin = glm::vec3(1e9f);
			box.boxMax = glm::vec3(-1e9f);
			for (int i = 0; i < 36; i += 3) {//12 triangles
				Triangle tri;
				glm::vec3 p[3];
				for (int k = 0; k < 3; k++) {
					int v = ruin.index_buffer_data[i + k];
					p[k] = glm::vec3(model * glm::vec4(ruin.vertex_buffer_data[3*v], ruin.vertex_buffer_data[3*v + 1], ruin.vertex_buffer_data[3*v + 2], 1.0f)); //world space
					box.boxMin = glm::min(box.boxMin, p[k]); //box
					box.boxMax = glm::max(box.boxMax, p[k]); //box
				}
				tri.v0 = p[0]; tri.v1 = p[1]; tri.v2 = p[2];
				tri.material = 0; //diffuse
				triangles.push_back(tri);
			}
			boxes.push_back(box);
		}
	}
}

//sn = 4 points
static std::vector<glm::vec3> getSunSamples() {
	glm::vec3 toSun = -sunDirection;//up to sun
	glm::vec3 side = glm::normalize(glm::cross(toSun, glm::vec3(0, 0, 1)));
	glm::vec3 upDir = glm::cross(side, toSun); //side + upDir = flat across sun face
	std::vector<glm::vec3> samples;
	for (int i = 0; i < shadowSamples; i++) {
		float angle = 2.0f * M_PI * i/shadowSamples;//poins split evenly
		float r = sunRadius * sqrt((i + 0.5f)/shadowSamples);//spiral
		samples.push_back(glm::normalize(toSun + side * cos(angle) * r + upDir * sin(angle) * r));
	}
	return samples;
}

//random buil;ding placement in chunks (lab 2)
static void generateChunk(int chunkX, int chunkZ, float chunkSize, std::vector<Building> &ruins, const std::vector<GLuint> &textures, GLuint programID, GLuint shadowProgramID) {
	//possible vals random can choose 
	float columnHeights[] = {2.0f, 2.5f, 3.0f, 4.0f}; // 4-8m
	float wallLengths[]   = {2.0f, 3.0f, 4.0f};
	float wallHeights[]   = {1.0f, 1.5f, 2.0f};
	float slabSizes[]     = {1.0f, 1.5f, 2.0f};
	float stoneHeights[]  = {1.5f, 2.0f, 2.5f};
	float archHeights[]   = {2.0f, 2.5f, 3.0f};
	float archSpans[]     = {1.5f, 2.0f, 2.5f};

	srand(chunkHash(chunkX, chunkZ)); //seeded per chunk
	rand();
	int count = rand() % 4; // 0 to 3 buildigns in chunk
	for (int i = 0; i < count; i++) {
		float x = chunkX * chunkSize + (rand() % (int)chunkSize); //positioning
		float z = chunkZ * chunkSize + (rand() % (int)chunkSize);
		if (glm::length(glm::vec2(x, z) - poolCentre) < poolRadius + poolShore) continue; //keep oasis clear
		int type = rand() % 5;

		if (type == 4) { //arch
			float columnHeight = archHeights[rand() % 3] * ruinScale; 
			float span = archSpans[rand() % 3] * ruinScale;
			float columnWidth = 0.5f * ruinScale;
			float lintelHeight = 0.4f * ruinScale;
			float rotationAngle = (float)(rand() % 360);
			GLuint randomTexture = textures[rand() % textures.size()];
			glm::vec3 side(cos(glm::radians(rotationAngle)) * span, 0.0f, -sin(glm::radians(rotationAngle)) * span); //direction
			float r = span + columnWidth;
			float ground = duneHeight(x, z);
			ground = glm::min(ground, duneHeight(x + r, z + r));
			ground = glm::min(ground, duneHeight(x + r, z - r));
			ground = glm::min(ground, duneHeight(x - r, z + r));
			ground = glm::min(ground, duneHeight(x - r, z - r));
			float baseY = ground - 0.3f;
			// left column
			ruins.emplace_back();
			ruins.back().initialize(glm::vec3(x, 0.0f, z) - side, glm::vec3(columnWidth, columnHeight, columnWidth), rotationAngle, glm::vec3(0, 1, 0), randomTexture, programID, shadowProgramID);
			ruins.back().position.y = baseY + columnHeight;
			// right column
			ruins.emplace_back();
			ruins.back().initialize(glm::vec3(x, 0.0f, z) + side, glm::vec3(columnWidth, columnHeight, columnWidth), rotationAngle, glm::vec3(0, 1, 0), randomTexture, programID, shadowProgramID);
			ruins.back().position.y = baseY + columnHeight;
			// connector
			ruins.emplace_back();
			ruins.back().initialize(glm::vec3(x, 0.0f, z), glm::vec3(span + columnWidth, lintelHeight, columnWidth), rotationAngle, glm::vec3(0, 1, 0), randomTexture, programID, shadowProgramID);
			ruins.back().position.y = baseY + 2.0f * columnHeight + lintelHeight; //top of columns
			continue;
		}
		ruins.emplace_back();
		glm::vec3 scale;
		if (type == 0) scale = glm::vec3(0.5f, columnHeights[rand() % 4], 0.5f); //col
		else if (type == 1) scale = glm::vec3(wallLengths[rand() % 3], wallHeights[rand() % 3], 0.35f); //wall
		else if (type == 2) scale = glm::vec3(slabSizes[rand() % 3], 0.6f, slabSizes[rand() % 3]);//slab
		else scale = glm::vec3(0.6f, stoneHeights[rand() % 3], 0.35f); //stone
		scale *= ruinScale; //bigger/smaller (1.75)
		float rotationAngle = (float)(rand() % 360); // random turn
		GLuint randomTexture = textures[rand() % textures.size()]; // random texture (Lab 2)
		ruins.back().initialize(glm::vec3(x, scale.y, z), scale, rotationAngle, glm::vec3(0, 1, 0), randomTexture, programID, shadowProgramID);
	}
	srand(chunkHash(chunkX + 1000, chunkZ - 1000));
	rand();
	if (rand() % 6 == 0) {//spawn odds
		float x = chunkX * chunkSize + 16 + (rand() % 32);
		float z = chunkZ * chunkSize + 16 + (rand() % 32);
		if (glm::length(glm::vec2(x, z) - poolCentre) > poolRadius + poolShore + 10.0f) { 
			float s = ruinScale * 1.5;//bigger than other building 
			float W = 1.5f * s;  
			float D = 1.5f * s; 
			float H = 2.5f * s;  
			float T = 0.15f * s; 
			glm::vec2 away = glm::normalize(glm::vec2(sunDirection.x, sunDirection.z)); 
			float angle = glm::degrees(atan2(away.x, away.y)) + (float)(rand() % 41 - 20); //face away from sun
			GLuint wallTexture = textures[rand() % textures.size()];
			float r = W + 2.0f * T; 
			float ground = duneHeight(x, z);
			ground = glm::min(ground, duneHeight(x + r, z + r));
			ground = glm::min(ground, duneHeight(x + r, z - r));
			ground = glm::min(ground, duneHeight(x - r, z + r));
			ground = glm::min(ground, duneHeight(x - r, z - r));
			glm::vec3 base(x, ground - 0.3f, z);
			addShrinePiece(ruins, base, angle, glm::vec3(0.0f, H * 0.5f, -D - T), glm::vec3(W + 2.0f * T, H * 0.5f, T), wallTexture, programID, shadowProgramID); // back 
			addShrinePiece(ruins, base, angle, glm::vec3(-W - T, H * 0.5f, 0.0f), glm::vec3(T, H * 0.5f, D), wallTexture, programID, shadowProgramID);//left 
			addShrinePiece(ruins, base, angle, glm::vec3(W + T, H * 0.5f, 0.0f), glm::vec3(T, H * 0.5f, D), wallTexture, programID, shadowProgramID);// right 
			addShrinePiece(ruins, base, angle, glm::vec3(0.0f, H + T, -T), glm::vec3(W + 2.0f * T, T, D + T), wallTexture, programID, shadowProgramID);// roof

			// runes
			glm::vec3 runeColors[] = {glm::vec3(8.0f, 4.0f, 1.0f), glm::vec3(1.0f, 6.0f, 8.0f), glm::vec3(7.0f, 1.0f, 6.0f)}; 
			int runeType = rand() % 3;
			float runeZ = -D + 0.05f * s; 
			float runeY = H * 0.5f;
			std::vector<glm::vec3> barCentres, barSizes;
			if (runeType == 0) { //line
				barCentres.push_back(glm::vec3(0.0f, runeY, runeZ)); barSizes.push_back(glm::vec3(0.08f, 0.6f, 0.03f) * s);
			} else if (runeType == 1) { //cross
				barCentres.push_back(glm::vec3(0.0f, runeY, runeZ)); barSizes.push_back(glm::vec3(0.08f, 0.6f, 0.03f) * s);
				barCentres.push_back(glm::vec3(0.0f, runeY + 0.15f * s, runeZ)); barSizes.push_back(glm::vec3(0.45f, 0.08f, 0.03f) * s);
			} else { //arch
				barCentres.push_back(glm::vec3(-0.35f * s, runeY, runeZ)); barSizes.push_back(glm::vec3(0.07f, 0.45f, 0.03f) * s);
				barCentres.push_back(glm::vec3(0.35f * s, runeY, runeZ)); barSizes.push_back(glm::vec3(0.07f, 0.45f, 0.03f) * s);
				barCentres.push_back(glm::vec3(0.0f, runeY + 0.45f * s, runeZ)); barSizes.push_back(glm::vec3(0.42f, 0.07f, 0.03f) * s);
			}
			for (size_t b = 0; b < barCentres.size(); b++) {
				addShrinePiece(ruins, base, angle, barCentres[b], barSizes[b], wallTexture, programID, shadowProgramID);
				ruins.back().emissiveColor = runeColors[runeType]; 
				ruins.back().isRune = true; // tell box.frag
			}
		}
	}
	for (int i = 0; i < 6; i++) { //add ruins to oasis for mirror reflection showcase
		float angle = 2.0f * M_PI * i/6.0f + 0.3f; //even
		float dist = poolRadius + 8.0f; 
		float x = poolCentre.x + cos(angle) * dist;
		float z = poolCentre.y + sin(angle) * dist;
		if ((int)floor(x/chunkSize) != chunkX || (int)floor(z/chunkSize) != chunkZ) continue; 
		glm::vec3 scale = glm::vec3(0.6f, 3.0f, 0.4f) * ruinScale;
		ruins.emplace_back();
		ruins.back().initialize(glm::vec3(x, scale.y, z), scale, glm::degrees(angle), glm::vec3(0, 1, 0), textures[i % textures.size()], programID, shadowProgramID);
	}
}

struct Fox {
	// Shader variable IDs
	GLuint mvpMatrixID;
	GLuint jointMatricesID;
	GLuint lightPositionID;
	GLuint lightIntensityID;
	GLuint programID;
	GLuint modelMatrixID;
	GLuint textureSamplerID;
	GLuint sunDirectionID;
	GLuint sunIntensityID;
	GLuint ambientLightID;
	GLuint lightSpaceMatrixID;
	GLuint shadowMapID;
	GLuint cameraPositionID;
	GLuint fogColorID;
	GLuint fogStartID;
	GLuint fogEndID;
	GLuint dustHeightID;
	GLuint emissiveColorID;
	GLuint textureID;
	//shadow on ground
	GLuint shadowProgramID;
	GLuint depthLightSpaceMatrixID;
	GLuint depthModelMatrixID;
	GLuint depthJointMatricesID;

	tinygltf::Model model;

	// Each VAO corresponds to each mesh primitive in the GLTF model
	struct PrimitiveObject {
		GLuint vao;
		std::map<int, GLuint> vbos;
	};
	std::vector<PrimitiveObject> primitiveObjects;

	// Skinning 
	struct SkinObject {
		// Transforms the geometry into the space of the respective joint
		std::vector<glm::mat4> inverseBindMatrices;  

		// Transforms the geometry following the movement of the joints
		std::vector<glm::mat4> globalJointTransforms;

		// Combined transforms
		std::vector<glm::mat4> jointMatrices;
	};
	std::vector<SkinObject> skinObjects;

	// Animation 
	struct SamplerObject {
		std::vector<float> input;
		std::vector<glm::vec4> output;
		int interpolation;
	};
	struct ChannelObject {
		int sampler;
		std::string targetPath;
		int targetNode;
	}; 
	struct AnimationObject {
		std::vector<SamplerObject> samplers;	// Animation data
	};
	std::vector<AnimationObject> animationObjects;

	glm::mat4 getNodeTransform(const tinygltf::Node& node) {
		glm::mat4 transform(1.0f); 

		if (node.matrix.size() == 16) {
			transform = glm::make_mat4(node.matrix.data());
		} else {
			if (node.translation.size() == 3) {
				transform = glm::translate(transform, glm::vec3(node.translation[0], node.translation[1], node.translation[2]));
			}
			if (node.rotation.size() == 4) {
				glm::quat q(node.rotation[3], node.rotation[0], node.rotation[1], node.rotation[2]);
				transform *= glm::mat4_cast(q);
			}
			if (node.scale.size() == 3) {
				transform = glm::scale(transform, glm::vec3(node.scale[0], node.scale[1], node.scale[2]));
			}
		}
		return transform;
	}

	void computeLocalNodeTransform(const tinygltf::Model& model, //= local transform
		int nodeIndex, 
		std::vector<glm::mat4> &localTransforms)
	{ //same as skeleton
		// TODO: your code here
		const tinygltf::Node &node = model.nodes[nodeIndex]; // get node data from model gltf file
		localTransforms[nodeIndex] = getNodeTransform(node); //get local transform & store it (4x4 matrix)
		int childIndex; //
		for (int i = 0; i < node.children.size(); ++i) {
			childIndex = node.children[i];
			computeLocalNodeTransform(model, childIndex, localTransforms); //recurse through func for each child
		}
	}

	void computeGlobalNodeTransform(const tinygltf::Model& model, //= parent transform * local transform
		const std::vector<glm::mat4> &localTransforms,
		int nodeIndex, const glm::mat4& parentTransform, 
		std::vector<glm::mat4> &globalTransforms)
	{ // same as skeleton
		// TODO: your code here
		const tinygltf::Node &node = model.nodes[nodeIndex];// get node data from model gltf file
		glm::mat4 globalTransform = parentTransform * localTransforms[nodeIndex];//calc parent position * local position (in comparison) 
		globalTransforms[nodeIndex] = globalTransform; //store
		int childIndex; //
		for (int i = 0; i < node.children.size(); ++i) {
			childIndex = node.children[i];
			computeGlobalNodeTransform(model, localTransforms, childIndex, globalTransform, globalTransforms); //recurse through func for each child (global is parent)
		}
	}

	std::vector<SkinObject> prepareSkinning(const tinygltf::Model &model) {
		std::vector<SkinObject> skinObjects;

		// In our Blender exporter, the default number of joints that may influence a vertex is set to 4, just for convenient implementation in shaders.

		for (size_t i = 0; i < model.skins.size(); i++) {
			SkinObject skinObject;

			const tinygltf::Skin &skin = model.skins[i];

			// Read inverseBindMatrices
			const tinygltf::Accessor &accessor = model.accessors[skin.inverseBindMatrices];
			assert(accessor.type == TINYGLTF_TYPE_MAT4);
			const tinygltf::BufferView &bufferView = model.bufferViews[accessor.bufferView];
			const tinygltf::Buffer &buffer = model.buffers[bufferView.buffer];
			const float *ptr = reinterpret_cast<const float *>(
            	buffer.data.data() + accessor.byteOffset + bufferView.byteOffset);
			
			skinObject.inverseBindMatrices.resize(accessor.count);
			for (size_t j = 0; j < accessor.count; j++) {
				float m[16];
				memcpy(m, ptr + j * 16, 16 * sizeof(float));
				skinObject.inverseBindMatrices[j] = glm::make_mat4(m);
			}

			assert(skin.joints.size() == accessor.count);

			skinObject.globalJointTransforms.resize(skin.joints.size());
			skinObject.jointMatrices.resize(skin.joints.size());

			// ----------------------------------------------
			// TODO: your code here to compute joint matrices
			// ----------------------------------------------
			// movs the vertices based on joints
			std::vector<glm::mat4> localTransforms(model.nodes.size()); //make matrices
			std::vector<glm::mat4> globalTransforms(model.nodes.size());
			for (int root : model.scenes[0].nodes){ //start at root
				computeLocalNodeTransform(model, root, localTransforms);
				computeGlobalNodeTransform(model, localTransforms, root, glm::mat4(1.0f), globalTransforms);
			}
			for (int k = 0; k < skin.joints.size(); ++k) { //joint matrix for each joint
				int nodeIndex = skin.joints[k];  
				skinObject.globalJointTransforms[k] = globalTransforms[nodeIndex];
				skinObject.jointMatrices[k] = globalTransforms[nodeIndex] *skinObject.inverseBindMatrices[k];
			}
			// ----------------------------------------------

			skinObjects.push_back(skinObject);
		}
		return skinObjects;
	}

	int findKeyframeIndex(const std::vector<float>& times, float animationTime) 
	{
		int left = 0;
		int right = times.size() - 1;

		while (left <= right) {
			int mid = (left + right) / 2;

			if (mid + 1 < times.size() && times[mid] <= animationTime && animationTime < times[mid + 1]) {
				return mid;
			}
			else if (times[mid] > animationTime) {
				right = mid - 1;
			}
			else { // animationTime >= times[mid + 1]
				left = mid + 1;
			}
		}

		// Target not found
		return times.size() - 2;
	}

	std::vector<AnimationObject> prepareAnimation(const tinygltf::Model &model) 
	{
		std::vector<AnimationObject> animationObjects;
		for (const auto &anim : model.animations) {
			AnimationObject animationObject;
			
			for (const auto &sampler : anim.samplers) {
				SamplerObject samplerObject;

				const tinygltf::Accessor &inputAccessor = model.accessors[sampler.input];
				const tinygltf::BufferView &inputBufferView = model.bufferViews[inputAccessor.bufferView];
				const tinygltf::Buffer &inputBuffer = model.buffers[inputBufferView.buffer];

				assert(inputAccessor.componentType == TINYGLTF_COMPONENT_TYPE_FLOAT);
				assert(inputAccessor.type == TINYGLTF_TYPE_SCALAR);

				// Input (time) values
				samplerObject.input.resize(inputAccessor.count);

				const unsigned char *inputPtr = &inputBuffer.data[inputBufferView.byteOffset + inputAccessor.byteOffset];
				const float *inputBuf = reinterpret_cast<const float*>(inputPtr);

				// Read input (time) values
				int stride = inputAccessor.ByteStride(inputBufferView);
				for (size_t i = 0; i < inputAccessor.count; ++i) {
					samplerObject.input[i] = *reinterpret_cast<const float*>(inputPtr + i * stride);
				}
				
				const tinygltf::Accessor &outputAccessor = model.accessors[sampler.output];
				const tinygltf::BufferView &outputBufferView = model.bufferViews[outputAccessor.bufferView];
				const tinygltf::Buffer &outputBuffer = model.buffers[outputBufferView.buffer];

				assert(outputAccessor.componentType == TINYGLTF_COMPONENT_TYPE_FLOAT);

				const unsigned char *outputPtr = &outputBuffer.data[outputBufferView.byteOffset + outputAccessor.byteOffset];
				const float *outputBuf = reinterpret_cast<const float*>(outputPtr);

				int outputStride = outputAccessor.ByteStride(outputBufferView);
				
				// Output values
				samplerObject.output.resize(outputAccessor.count);
				
				for (size_t i = 0; i < outputAccessor.count; ++i) {

					if (outputAccessor.type == TINYGLTF_TYPE_VEC3) {
						memcpy(&samplerObject.output[i], outputPtr + i * 3 * sizeof(float), 3 * sizeof(float));
					} else if (outputAccessor.type == TINYGLTF_TYPE_VEC4) {
						memcpy(&samplerObject.output[i], outputPtr + i * 4 * sizeof(float), 4 * sizeof(float));
					} else {
						std::cout << "Unsupport accessor type ..." << std::endl;
					}

				}

				animationObject.samplers.push_back(samplerObject);			
			}

			animationObjects.push_back(animationObject);
		}
		return animationObjects;
	}

	void updateAnimation(const tinygltf::Model &model,  const tinygltf::Animation &anim,  const AnimationObject &animationObject, float time, std::vector<glm::vec3> &nodeT, std::vector<glm::quat> &nodeR, std::vector<glm::vec3> &nodeS){
		// There are many channels so we have to accumulate the transforms 
		for (const auto &channel : anim.channels) {
			
			int targetNodeIndex = channel.target_node;
			const auto &sampler = anim.samplers[channel.sampler];
			
			// Access output (value) data for the channel
			const tinygltf::Accessor &outputAccessor = model.accessors[sampler.output];
			const tinygltf::BufferView &outputBufferView = model.bufferViews[outputAccessor.bufferView];
			const tinygltf::Buffer &outputBuffer = model.buffers[outputBufferView.buffer];

			// Calculate current animation time (wrap if necessary)
			const std::vector<float> &times = animationObject.samplers[channel.sampler].input;
			float animationTime = fmod(time, times.back());
			
			// ----------------------------------------------------------
			// TODO: Find a keyframe for getting animation data 
			// ----------------------------------------------------------
			//same as skeleton
			int keyframeIndex = findKeyframeIndex(times, animationTime);
			int nextIndex = glm::min(keyframeIndex + 1, (int)times.size() - 1);
			//int keyframeIndex = 0; //default to first keyframe

			//lecture fromula = 𝐿_𝑖(𝑡) = (1 − 𝑡) 𝑃_𝑖 + 𝑡 𝑃_(𝑖+1)
			//t = interepolatioon , 𝑃_𝑖 = val at t_0, 𝑃_(𝑖+1)= val at t_1
			float t_0 = times[keyframeIndex]; //current keyfram time
			float t_1 = times[nextIndex]; //next keyframe time
			float t = (t_1 > t_0) ? (animationTime - t_0)/(t_1 - t_0) : 0.0f;//normalised time between t_0/ t_1
			const unsigned char *outputPtr = &outputBuffer.data[outputBufferView.byteOffset + outputAccessor.byteOffset];
			// -----------------------------------------------------------
			// TODO: Add interpolation for smooth animation
			// -----------------------------------------------------------
			if (channel.target_path == "translation") {
				glm::vec3 translation0, translation1; //translation at t_0 and t_1
				memcpy(&translation0, outputPtr + keyframeIndex * 3 * sizeof(float), 3 * sizeof(float));
				memcpy(&translation1, outputPtr + nextIndex * 3 * sizeof(float), 3 * sizeof(float));//copys buffer
				//𝐿_𝑖(𝑡) = (1 − 𝑡) 𝑃_𝑖 + 𝑡 𝑃_(𝑖+1)
				nodeT[targetNodeIndex] = float(1.0f - t) * translation0 + t * translation1; //linear interpolation (T only)
			} else if (channel.target_path == "rotation") {
				glm::quat rotation0, rotation1;
				memcpy(&rotation0, outputPtr + keyframeIndex * 4 * sizeof(float), 4 * sizeof(float));
				memcpy(&rotation1, outputPtr + nextIndex * 4 * sizeof(float), 4 * sizeof(float));
				if (glm::dot(rotation0, rotation1) < 0.0f) rotation1 = -rotation1; //q & -q = same rotation
				nodeR[targetNodeIndex] = glm::normalize((1.0f - t) * rotation0 + t * rotation1);//sphere interpolation (R only)
			} else if (channel.target_path == "scale") {
				glm::vec3 scale0, scale1;
				memcpy(&scale0, outputPtr + keyframeIndex * 3 * sizeof(float), 3 * sizeof(float));
				memcpy(&scale1, outputPtr + nextIndex * 3 * sizeof(float), 3 * sizeof(float));
				nodeS[targetNodeIndex] = float(1.0f - t) * scale0 + t * scale1; //linear interpolation (S only)
		}
		}
	}

	void updateSkinning(const std::vector<glm::mat4> &nodeTransforms) {

		// -------------------------------------------------
		// TODO: Recompute joint matrices 
		// -------------------------------------------------
		for (SkinObject &skinObject : skinObjects) {//ssame as prepare skinning but with animated transforms
        const tinygltf::Skin &skin = model.skins[0];
        for (int i = 0; i < skin.joints.size(); ++i) {
            int nodeIndex = skin.joints[i];
            skinObject.globalJointTransforms[i] = nodeTransforms[nodeIndex];
            skinObject.jointMatrices[i] = nodeTransforms[nodeIndex] * skinObject.inverseBindMatrices[i];
        }
    }
	}

	void update(float time) { 
		// -------------------------------------------------
		// TODO: your code here 
		// -------------------------------------------------
		if (model.animations.size() > 0) {
        const tinygltf::Animation &animation = model.animations[foxAni];
        const AnimationObject &animationObject = animationObjects[foxAni];
		//rest pose of every node(Translation Rotation Scale)
		std::vector<glm::vec3> nodeT(model.nodes.size(), glm::vec3(0.0f));
		std::vector<glm::quat> nodeR(model.nodes.size(), glm::quat(1.0f, 0.0f, 0.0f, 0.0f));
		std::vector<glm::vec3> nodeS(model.nodes.size(), glm::vec3(1.0f));
		for (size_t i = 0; i < model.nodes.size(); i++) {
			const tinygltf::Node &node = model.nodes[i];
			if (node.translation.size() == 3) nodeT[i] = glm::vec3(node.translation[0], node.translation[1], node.translation[2]);
			if (node.rotation.size() == 4) nodeR[i] = glm::quat(node.rotation[3], node.rotation[0], node.rotation[1], node.rotation[2]); // glm quat = (w,x,y,z); glTF = (x,y,z,w)
			if (node.scale.size() == 3) nodeS[i] = glm::vec3(node.scale[0], node.scale[1], node.scale[2]);
		}
        updateAnimation(model, animation, animationObject, time, nodeT, nodeR, nodeS);
        std::vector<glm::mat4> nodeTransforms(model.nodes.size()); //local transforms
		for (size_t i = 0; i < model.nodes.size(); i++) {
			nodeTransforms[i] = glm::translate(glm::mat4(1.0f), nodeT[i]) * glm::mat4_cast(nodeR[i]) * glm::scale(glm::mat4(1.0f), nodeS[i]);
		}
		std::vector<glm::mat4> globalTransforms(model.nodes.size());// global transforms
		for (int root : model.scenes[0].nodes) {
			computeGlobalNodeTransform(model, nodeTransforms, root, glm::mat4(1.0f), globalTransforms);
		}
		updateSkinning(globalTransforms); //get joint matrices
		}
	}

	bool loadModel(tinygltf::Model &model, const char *filename) {
		tinygltf::TinyGLTF loader;
		std::string err;
		std::string warn;

		bool res = loader.LoadASCIIFromFile(&model, &err, &warn, filename);
		if (!warn.empty()) {
			std::cout << "WARN: " << warn << std::endl;
		}

		if (!err.empty()) {
			std::cout << "ERR: " << err << std::endl;
		}

		if (!res)
			std::cout << "Failed to load glTF: " << filename << std::endl;
		else
			std::cout << "Loaded glTF: " << filename << std::endl;

		return res;
	}

	void initialize() {
		// Modify your path if needed
		if (!loadModel(model, "../DesertJourney/assets/model/fox/Fox.gltf")) {
			return;
		}

		// Prepare buffers for rendering 
		primitiveObjects = bindModel(model);

		// Prepare joint matrices
		skinObjects = prepareSkinning(model);

		// Prepare animation data 
		animationObjects = prepareAnimation(model);

		// Create and compile our GLSL program from the shaders
		programID = LoadShadersFromFile("../DesertJourney/shader/fox.vert", "../DesertJourney/shader/fox.frag");
		if (programID == 0)
		{
			std::cerr << "Failed to load shaders." << std::endl;
		}
		//shadow shader
		shadowProgramID = LoadShadersFromFile("../DesertJourney/shader/shadowf.vert", "../DesertJourney/shader/shadowf.frag");
		depthLightSpaceMatrixID = glGetUniformLocation(shadowProgramID, "lightSpaceMatrix");
		depthModelMatrixID = glGetUniformLocation(shadowProgramID, "model");
		depthJointMatricesID = glGetUniformLocation(shadowProgramID, "jointMatrices");

		// Get a handle for GLSL variables
		mvpMatrixID = glGetUniformLocation(programID, "MVP");
		jointMatricesID = glGetUniformLocation(programID, "jointMatrices"); //for shader
		modelMatrixID = glGetUniformLocation(programID, "model");
		textureSamplerID = glGetUniformLocation(programID, "textureSampler");
		sunDirectionID = glGetUniformLocation(programID, "sunDirection");
		sunIntensityID = glGetUniformLocation(programID, "sunIntensity");
		ambientLightID = glGetUniformLocation(programID, "ambientLight");
		lightSpaceMatrixID = glGetUniformLocation(programID, "lightSpaceMatrix");
		shadowMapID = glGetUniformLocation(programID, "shadowMap");
		cameraPositionID = glGetUniformLocation(programID, "cameraPosition");
		fogColorID = glGetUniformLocation(programID, "fogColor");
		fogStartID = glGetUniformLocation(programID, "fogStart");
		fogEndID = glGetUniformLocation(programID, "fogEnd");
		dustHeightID = glGetUniformLocation(programID, "dustHeight");
		emissiveColorID = glGetUniformLocation(programID, "emissiveColor");

		// Fox texture 
		const tinygltf::Image &image = model.images[0];
		GLenum format = (image.component == 4) ? GL_RGBA : GL_RGB;
		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexImage2D(GL_TEXTURE_2D, 0, format, image.width, image.height, 0, format, GL_UNSIGNED_BYTE, image.image.data());
		glGenerateMipmap(GL_TEXTURE_2D);
	}

	void bindMesh(std::vector<PrimitiveObject> &primitiveObjects,
				tinygltf::Model &model, tinygltf::Mesh &mesh) {

		std::map<int, GLuint> vbos;
		for (size_t i = 0; i < model.bufferViews.size(); ++i) {
			const tinygltf::BufferView &bufferView = model.bufferViews[i];

			int target = bufferView.target;
			
			if (bufferView.target == 0) { 
				// The bufferView with target == 0 in our model refers to 
				// the skinning weights, for 25 joints, each 4x4 matrix (16 floats), totaling to 400 floats or 1600 bytes. 
				// So it is considered safe to skip the warning.
				//std::cout << "WARN: bufferView.target is zero" << std::endl;
				continue;
			}

			const tinygltf::Buffer &buffer = model.buffers[bufferView.buffer];
			GLuint vbo;
			glGenBuffers(1, &vbo);
			glBindBuffer(target, vbo);
			glBufferData(target, bufferView.byteLength,
						&buffer.data.at(0) + bufferView.byteOffset, GL_STATIC_DRAW);
			
			vbos[i] = vbo;
		}

		// Each mesh can contain several primitives (or parts), each we need to 
		// bind to an OpenGL vertex array object
		for (size_t i = 0; i < mesh.primitives.size(); ++i) {

			tinygltf::Primitive primitive = mesh.primitives[i];
			GLuint vao;
			glGenVertexArrays(1, &vao);
			glBindVertexArray(vao);

			for (auto &attrib : primitive.attributes) {
				tinygltf::Accessor accessor = model.accessors[attrib.second];
				int byteStride =
					accessor.ByteStride(model.bufferViews[accessor.bufferView]);
				glBindBuffer(GL_ARRAY_BUFFER, vbos[accessor.bufferView]);

				int size = 1;
				if (accessor.type != TINYGLTF_TYPE_SCALAR) {
					size = accessor.type;
				}

				int vaa = -1;
				if (attrib.first.compare("POSITION") == 0) vaa = 0;
				if (attrib.first.compare("NORMAL") == 0) vaa = 1;
				if (attrib.first.compare("TEXCOORD_0") == 0) vaa = 2;
				if (attrib.first.compare("JOINTS_0") == 0) vaa = 3;
				if (attrib.first.compare("WEIGHTS_0") == 0) vaa = 4;
				if (vaa > -1) {
					glEnableVertexAttribArray(vaa);
					glVertexAttribPointer(vaa, size, accessor.componentType,
										accessor.normalized ? GL_TRUE : GL_FALSE,
										byteStride, BUFFER_OFFSET(accessor.byteOffset));
				} else {
					std::cout << "vaa missing: " << attrib.first << std::endl;
				}
			}

			// Record VAO for later use
			PrimitiveObject primitiveObject;
			primitiveObject.vao = vao;
			primitiveObject.vbos = vbos;
			primitiveObjects.push_back(primitiveObject);

			glBindVertexArray(0);
		}
	}

	void bindModelNodes(std::vector<PrimitiveObject> &primitiveObjects, 
						tinygltf::Model &model,
						tinygltf::Node &node) {
		// Bind buffers for the current mesh at the node
		if ((node.mesh >= 0) && (node.mesh < model.meshes.size())) {
			bindMesh(primitiveObjects, model, model.meshes[node.mesh]);
		}

		// Recursive into children nodes
		for (size_t i = 0; i < node.children.size(); i++) {
			assert((node.children[i] >= 0) && (node.children[i] < model.nodes.size()));
			bindModelNodes(primitiveObjects, model, model.nodes[node.children[i]]);
		}
	}

	std::vector<PrimitiveObject> bindModel(tinygltf::Model &model) {
		std::vector<PrimitiveObject> primitiveObjects;

		const tinygltf::Scene &scene = model.scenes[model.defaultScene];
		for (size_t i = 0; i < scene.nodes.size(); ++i) {
			assert((scene.nodes[i] >= 0) && (scene.nodes[i] < model.nodes.size()));
			bindModelNodes(primitiveObjects, model, model.nodes[scene.nodes[i]]);
		}

		return primitiveObjects;
	}

	void drawMesh(const std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh) {
		
		for (size_t i = 0; i < mesh.primitives.size(); ++i) 
		{
			GLuint vao = primitiveObjects[i].vao;
			std::map<int, GLuint> vbos = primitiveObjects[i].vbos;

			glBindVertexArray(vao);

			tinygltf::Primitive primitive = mesh.primitives[i];
			if (primitive.indices >= 0){
				tinygltf::Accessor indexAccessor = model.accessors[primitive.indices];
				glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbos.at(indexAccessor.bufferView));
				glDrawElements(primitive.mode, indexAccessor.count, indexAccessor.componentType, BUFFER_OFFSET(indexAccessor.byteOffset));
			} else {
				// no index buffer (Fox) = draw the vertices in order
				int vertexCount = model.accessors[primitive.attributes.at("POSITION")].count;
				glDrawArrays(primitive.mode, 0, vertexCount);
			}
			glBindVertexArray(0);
		}
	}

	void drawModelNodes(const std::vector<PrimitiveObject>& primitiveObjects,
						tinygltf::Model &model, tinygltf::Node &node) {
		// Draw the mesh at the node, and recursively do so for children nodes
		if ((node.mesh >= 0) && (node.mesh < model.meshes.size())) {
			drawMesh(primitiveObjects, model, model.meshes[node.mesh]);
		}
		for (size_t i = 0; i < node.children.size(); i++) {
			drawModelNodes(primitiveObjects, model, model.nodes[node.children[i]]);
		}
	}
	void drawModel(const std::vector<PrimitiveObject>& primitiveObjects,
				tinygltf::Model &model) {
		// Draw all nodes
		const tinygltf::Scene &scene = model.scenes[model.defaultScene];
		for (size_t i = 0; i < scene.nodes.size(); ++i) {
			drawModelNodes(primitiveObjects, model, model.nodes[scene.nodes[i]]);
		}
	}

	void renderDepth(glm::mat4 lightSpaceMatrix, glm::mat4 modelMatrix) { //get depth from sun
		glUseProgram(shadowProgramID); //depth shader
		glUniformMatrix4fv(depthLightSpaceMatrixID, 1, GL_FALSE, &lightSpaceMatrix[0][0]); //proj matrix
		glUniformMatrix4fv(depthModelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);
		glUniformMatrix4fv(depthJointMatricesID, skinObjects[0].jointMatrices.size(), GL_FALSE, glm::value_ptr(skinObjects[0].jointMatrices[0]));
		drawModel(primitiveObjects, model);
	}

	void render(glm::mat4 cameraMatrix, glm::mat4 lightSpaceMatrix, glm::mat4 modelMatrix) {
		glUseProgram(programID);
		
		// Set camera + model
		glm::mat4 mvp = cameraMatrix * modelMatrix;
		glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
		glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);

		// -----------------------------------------------------------------
		// TODO: Set animation data for linear blend skinning in shader
		// -----------------------------------------------------------------
		glUniformMatrix4fv(jointMatricesID, skinObjects[0].jointMatrices.size(), GL_FALSE, glm::value_ptr(skinObjects[0].jointMatrices[0]));// -----------------------------------------------------------------

		// Set light data 
		glUniform3fv(sunDirectionID, 1, &sunDirection[0]);
		glUniform3fv(sunIntensityID, 1, &sunIntensity[0]);
		glUniform3fv(ambientLightID, 1, &ambientLight[0]);

		//fog data
		glUniform3fv(cameraPositionID, 1, &eye_center[0]);
		glUniform3fv(fogColorID, 1, &fogColor[0]);
		glUniform1f(fogStartID, fogStart);
		glUniform1f(fogEndID, fogEnd);
		glUniform1f(dustHeightID, dustHeight);
		glm::vec3 noGlow(0.0f);
		glUniform3fv(emissiveColorID, 1, &noGlow[0]); // fox doesn't glow

		//shadow data
		glUniformMatrix4fv(lightSpaceMatrixID, 1, GL_FALSE, &lightSpaceMatrix[0][0]);
		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D, shadowDepth);
		glUniform1i(shadowMapID, 2);

		//fox texture
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, textureID);
		glUniform1i(textureSamplerID, 0);

		// Draw the GLTF model
		drawModel(primitiveObjects, model);
	}

	void cleanup() {
		glDeleteTextures(1, &textureID);
		glDeleteProgram(programID);
		glDeleteProgram(shadowProgramID);
	}
}; 

int main(void)
{
	// Initialise GLFW
	if (!glfwInit())
	{
		std::cerr << "Failed to initialize GLFW." << std::endl;
		return -1;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // For MacOS
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_RESIZABLE, GL_FALSE); // fixed size

	// Open a window and create its OpenGL context
	window = glfwCreateWindow(windowWidth, windowHeight, "Desert Journey", NULL, NULL);
	if (window == NULL)
	{
		std::cerr << "Failed to open a GLFW window." << std::endl;
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);
	glfwSwapInterval(1);

	// Ensure we can capture the escape key being pressed below
	glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);
	glfwSetKeyCallback(window, key_callback);
	glfwSetCursorPosCallback(window, cursor_callback);

	// Load OpenGL functions, gladLoadGL returns the loaded version, 0 on error.
	int version = gladLoadGL(glfwGetProcAddress);
	if (version == 0)
	{
		std::cerr << "Failed to initialize OpenGL context." << std::endl;
		return -1;
	}
	makeFBO();
	makeSceneFBO();
	makeBloomFBO();
	makeOcclusionFBO();
	makeRayFBO();


	// Background
	glClearColor(0.2f, 0.2f, 0.25f, 0.0f);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);

	// Our 3D character
	Fox fox;
	fox.initialize();

	//skybox init
	Sky sky;
	sky.initialize();

	Sand sand;
    sand.initialize("../DesertJourney/assets/textures/Sandtextures/dense_sand_diff_4k.jpg");

	std::vector<GLuint> buildingTextures;
	buildingTextures.push_back(LoadTextureTileBox("../DesertJourney/assets/textures/BuildingTextures/defense_wall/textures/defense_wall_02_diff_4k.jpg"));
	buildingTextures.push_back(LoadTextureTileBox("../DesertJourney/assets/textures/BuildingTextures/old_stone_wall/textures/old_stone_wall_diff_4k.jpg"));
	buildingTextures.push_back(LoadTextureTileBox("../DesertJourney/assets/textures/BuildingTextures/rock_wall/textures/rock_wall_11_diff_4k.jpg"));
	GLuint buildingProgramID = LoadShadersFromFile("../DesertJourney/shader/box.vert", "../DesertJourney/shader/box.frag");
	if (buildingProgramID == 0) {
		std::cerr << "Failed to load building shaders." << std::endl;
	}
	GLuint shadowProgramID = LoadShadersFromFile("../DesertJourney/shader/shadow.vert", "../DesertJourney/shader/shadow.frag");
	if (shadowProgramID == 0) {
		std::cerr << "Failed to load shaders." << std::endl;
	}
	std::map<std::pair<int, int>, std::vector<Building>> chunkCache; //buildings build for eahc chunk rendered

	Model m;
	m.load("../DesertJourney/assets/model/rock/namaqualand_boulder_03_4k.obj", "../DesertJourney/assets/model/rock/namaqualand_boulder_03_diff_4k.jpg", 2.0f, glm::vec3(4.0f, duneHeight(4.0f, 6.0f) - 0.2f, 6.0f), buildingProgramID, shadowProgramID);
	// tree: trunk and leaves are separate files/textures, loaded in the file's own coordinates so they line up
	Model treeTrunk, treeLeaves;
	treeTrunk.load("../DesertJourney/assets/model/Tree01/Trunk/quiver_tree_01_4k.obj", "../DesertJourney/assets/model/Tree01/Trunk/quiver_tree_01_trunk_diff_4k.png", 0.0f, glm::vec3(0.0f), buildingProgramID, shadowProgramID);
	treeLeaves.load("../DesertJourney/assets/model/Tree01/Leaves/quiver_tree_leaves_01_4k.obj", "../DesertJourney/assets/model/Tree01/Leaves/quiver_tree_01_leaf_diff_4k.png", 0.0f, glm::vec3(0.0f), buildingProgramID, shadowProgramID, true);

	Model tree2;
	tree2.load("../DesertJourney/assets/model/Tree02/quiver_tree_02_4k.obj", "../DesertJourney/assets/model/Tree02/quiver_tree_02_diff_4k.jpg", 6.0f, glm::vec3(0.0f), buildingProgramID, shadowProgramID, true);
	std::vector<ModelInstance> trees;
	float treeScale = 3.0f;
	int treeCount = 3;
	for (int i = 0; i < treeCount; i++) { // trees around oasis
		float angle = 2.0f * M_PI * (i + 0.5f)/treeCount + (rand() % 100)/100.0f * 0.4f;
		float dist = poolRadius + 12.0f + (rand() % 100)/100.0f * 8.0f; // 32-40m from centre (shore)
		float x = poolCentre.x + cos(angle) * dist;
		float z = poolCentre.y + sin(angle) * dist;
		ModelInstance t;
		t.scale = treeScale * (0.8f + (rand() % 100)/100.0f * 0.4f); // variety
		t.rotationAngle = (float)(rand() % 360);
		t.position = glm::vec3(x, duneHeight(x, z) - 0.1f, z);
		trees.push_back(t);
	}
	std::vector<ModelInstance> trees2;
	int tree2Count = 3;
	for (int i = 0; i < tree2Count; i++) { //tree2

		float angle = 2.0f * M_PI * i / tree2Count + (rand() % 100)/100.0f * 0.4f; // offset from Tree1
		float dist = poolRadius + 12.0f + (rand() % 100)/100.0f * 8.0f;
		float x = poolCentre.x + cos(angle) * dist;
		float z = poolCentre.y + sin(angle) * dist;
		ModelInstance t;
		t.scale = 0.8f + (rand() % 100)/100.0f * 0.4f; // variety
		t.rotationAngle = (float)(rand() % 360);
		t.position = glm::vec3(x, duneHeight(x, z) - 0.1f, z);
		trees2.push_back(t);
	}
	Building beacon;
	beacon.initialize(glm::vec3(0.0f), glm::vec3(8.0f, 100.0f, 8.0f), 0.0f, glm::vec3(0, 1, 0), buildingTextures[0], buildingProgramID, shadowProgramID);
	beacon.emissiveColor = beaconColor;
	Pool pool; 
	pool.initialize();
	Screen screen;
	AmbientOcclusion ambientOcclusion;
	ambientOcclusion.initialize();
	Screen occlusionBlur;
	occlusionBlur.initialize("../DesertJourney/shader/occlusionBlur.frag");
	Screen bright;
	bright.initialize("../DesertJourney/shader/bright.frag");
	Screen blur;
	blur.initialize("../DesertJourney/shader/blur.frag");
	screen.initialize("../DesertJourney/shader/post.frag");
	// Camera setup
    glm::mat4 viewMatrix, projectionMatrix;
	projectionMatrix = glm::perspective(glm::radians(FoV), (float)windowWidth / windowHeight, zNear, zFar);

	// Time and frame rate tracking
	static double lastTime = glfwGetTime();
	float time = 0.0f;// Animation time 
	float fTime = 0.0f;// Time for measuring fps
	unsigned long frames = 0;

	//Ray tracer
	std::vector<Triangle> rayTriangles;
	std::vector<Box> rayBoxes;
	std::vector<glm::vec4> rayNormalData(rayWidth * rayHeight); //from GPU - n
	std::vector<float> rayDepthData(rayWidth * rayHeight); //d from gpu 
	std::vector<glm::vec4> rayResult(rayWidth * rayHeight); //1 = lit, 0 =shadow
	int lastChunkX = 99999, lastChunkZ = 99999; //forces 1st frame 
	do
	{
		// Update states for animation
        double currentTime = glfwGetTime();
        float deltaTime = float(currentTime - lastTime);
		lastTime = currentTime;

		if (playAnimation) {
			time += deltaTime * playbackSpeed;
			fox.update(time);
		}

		// Rendering
		updateCamera(deltaTime); //runs every frame
		int cameraChunkX = (int)floor(eye_center.x/sand.chunkSize); //current chunk
		int cameraChunkZ = (int)floor(eye_center.z/sand.chunkSize);
		//build for new chunks in range
		for (int dz = -chunkRadius; dz <= chunkRadius; dz++) {
			for (int dx = -chunkRadius; dx <= chunkRadius; dx++) {
				std::pair<int, int> key(cameraChunkX + dx, cameraChunkZ + dz);
				if (chunkCache.find(key) == chunkCache.end()) { //if no chunk then gen and store
					generateChunk(key.first, key.second, sand.chunkSize, chunkCache[key], buildingTextures, buildingProgramID, shadowProgramID);
				}
			}
		}
		for (auto it = chunkCache.begin(); it != chunkCache.end(); ) { //drop if out of range 
			if (abs(it->first.first - cameraChunkX) > chunkRadius || abs(it->first.second - cameraChunkZ) > chunkRadius) {//determines if in/out of ranage
				for (Building &ruin : it->second) { //cleanup
					ruin.cleanup();
				}
				it = chunkCache.erase(it);
			} else {
				++it;
			}
		}
		if (cameraChunkX != lastChunkX || cameraChunkZ != lastChunkZ) { // new chunk only
			gatherTriangles(chunkCache, cameraChunkX, cameraChunkZ, rayTriangles, rayBoxes);
			lastChunkX = cameraChunkX;
			lastChunkZ = cameraChunkZ;
		}
		beacon.position = glm::vec3(eye_center.x + beaconDirection.x * beaconDistance, eye_center.y + 60.0f, eye_center.z + beaconDirection.y * beaconDistance);//fixed dist in fixed direction
		//updateSun(deltaTime); //for day night cycle
		glm::vec3 sunPosition = eye_center - sunDirection * 50.0f; //sun pos = same direction of the sun in the sky (sun always above camera)
		glm::mat4 lightView = glm::lookAt(sunPosition, sunPosition + sunDirection, lightUp); //looks in direction light travels
		glm::mat4 lightProjection = glm::ortho(-shadowSize, shadowSize, -shadowSize, shadowSize, depthNear, depthFar); //ortho for sun liht (parallel sides)
		glm::mat4 lightSpaceMatrix = lightProjection * lightView; //combine view and proj  for matrix
		glm::mat4 foxModel = glm::translate(glm::mat4(1.0f), foxPosition) * glm::rotate(glm::mat4(1.0f), foxFace, glm::vec3(0.0f, 1.0f, 0.0f)) * glm::scale(glm::mat4(1.0f), glm::vec3(foxScale));
		glViewport(0, 0, shadowMapWidth, shadowMapHeight);//render with shadow map
		glBindFramebuffer(GL_FRAMEBUFFER, FBO);
		glClear(GL_DEPTH_BUFFER_BIT);
		if (!(rayOn && rayBlend > 0.01f)) for (auto &chunk : chunkCache) { //draws every building to shadow map from sun view
			for (Building &ruin : chunk.second) {
				ruin.renderDepth(lightSpaceMatrix);
			}
		}
		m.renderDepth(lightSpaceMatrix, glm::mat4(1.0f)); 
		for (ModelInstance &t : trees) {
			treeTrunk.renderDepth(lightSpaceMatrix, t.getModelMatrix()); 
		}
		for (ModelInstance &t : trees2) {
			tree2.renderDepth(lightSpaceMatrix, t.getModelMatrix());
		}
		fox.renderDepth(lightSpaceMatrix, foxModel); //fox shadow
		glBindFramebuffer(GL_FRAMEBUFFER, sceneFBO); //off screen
		//reset back to notrmal rendering
		int screenWidth, screenHeight; 
		glfwGetFramebufferSize(window, &screenWidth, &screenHeight);
		glViewport(0, 0, screenWidth, screenHeight);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		viewMatrix = glm::lookAt(eye_center, lookat, up);
		sky.render(projectionMatrix, viewMatrix, eye_center);
		glm::mat4 vp = projectionMatrix * viewMatrix;
		int chunkX = (int)floor(eye_center.x/sand.chunkSize); // current chunk
		int chunkZ = (int)floor(eye_center.z/sand.chunkSize);
		for (int dz = -chunkRadius; dz <= chunkRadius; dz++) {
			for (int dx = -chunkRadius; dx <= chunkRadius; dx++) {
				if (chunkBehindCamera(chunkX + dx, chunkZ + dz, sand.chunkSize)) continue;//skip
				glm::vec2 chunkOrigin((chunkX + dx) * sand.chunkSize, (chunkZ + dz) * sand.chunkSize);
				sand.render(vp, lightSpaceMatrix, chunkOrigin); //draw chunks around camera (3)
			}
		}
		pool.render(vp);
		for (auto &chunk : chunkCache) { //renders all ruins
			if (chunkBehindCamera(chunk.first.first, chunk.first.second, sand.chunkSize)) continue; //skip
			for (Building &ruin : chunk.second) {
				ruin.render(vp, lightSpaceMatrix);
			}
		}
		beacon.render(vp, lightSpaceMatrix);
		m.render(vp, lightSpaceMatrix, glm::mat4(1.0f)); // boulder already placed in load
		for (ModelInstance &t : trees) {
			treeTrunk.render(vp, lightSpaceMatrix, t.getModelMatrix());
			treeLeaves.render(vp, lightSpaceMatrix, t.getModelMatrix());
		}
		for (ModelInstance &t : trees2) {
			tree2.render(vp, lightSpaceMatrix, t.getModelMatrix());
		}
		fox.render(vp, lightSpaceMatrix, foxModel);
		if (rayOn) { //cpu ray tracer
			glBindFramebuffer(GL_READ_FRAMEBUFFER, sceneFBO);
			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, rayFBO);
			glReadBuffer(GL_COLOR_ATTACHMENT1); //normals
			glBlitFramebuffer(0, 0, fbWidth, fbHeight, 0, 0, rayWidth, rayHeight, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST); //1/4
			glBindFramebuffer(GL_READ_FRAMEBUFFER, rayFBO);
			glReadBuffer(GL_COLOR_ATTACHMENT0);
			glReadPixels(0, 0, rayWidth, rayHeight, GL_RGBA, GL_FLOAT, rayNormalData.data()); //gpu to cpu normals
			glReadPixels(0, 0, rayWidth, rayHeight, GL_DEPTH_COMPONENT, GL_FLOAT, rayDepthData.data()); //gpu to cpu depth
			//soft shadow
			glm::mat4 inverseVP = glm::inverse(projectionMatrix * viewMatrix); // screen to world
			std::vector<glm::vec3> sunSamples = getSunSamples();
			#pragma omp parallel for schedule(dynamic)//parallel processing 
			for (int y = 0; y < rayHeight; y++) { 
				for (int x = 0; x < rayWidth; x++) { //go thorough all pixels
					int i = y * rayWidth + x;
					float depth = rayDepthData[i];
					if (depth >= 1.0f) { rayResult[i] = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f); continue; } //sky
					glm::vec4 ndc((x + 0.5f)/rayWidth * 2.0f - 1.0f, (y + 0.5f)/rayHeight * 2.0f - 1.0f, depth * 2.0f - 1.0f, 1.0f);//-1 - 1
					glm::vec4 world = inverseVP * ndc;
					glm::vec3 P = glm::vec3(world)/world.w; // world pos
					glm::vec3 N = glm::normalize(glm::vec3(rayNormalData[i]));
					int lit = 0;//rays that reach sun
					for (int s = 0; s < shadowSamples; s++) {//each ray point to sun point
						Ray shadowRay;
						shadowRay.origin = P + N * 0.05f; //off surface
						shadowRay.direction = sunSamples[s];
						if (!isOccluded(shadowRay, rayTriangles, rayBoxes, 100.0f)) lit++;
					}
					rayResult[i] = glm::vec4(0.0f, 0.0f, 0.0f, lit/(float)shadowSamples); //vis - 0 - 1
					//mirror reflection
					if (rayNormalData[i].w > 0.5f) {//water only
						glm::vec3 viewDir = glm::normalize(P - eye_center); //camera to pixel
						Ray mirrorRay;
						mirrorRay.origin = P + N * 0.05f;
						mirrorRay.direction = glm::reflect(viewDir, N); //bounce
						Hit hit;
						glm::vec3 color = skyColor * 2.0f; //miss = sky
						if (traceRay(mirrorRay, rayTriangles, rayBoxes, 200.0f, hit)) {//does ray hit anything
							float diffuse = glm::max(glm::dot(hit.normal, -sunDirection), 0.0f); //Lambert (lab 3)
							color = ruinColor * (sunIntensity * diffuse + ambientLight);
						}
						rayResult[i] = glm::vec4(color, rayResult[i].a); //rgb = reflection, a = shadow
					}
				}
			}
			glBindTexture(GL_TEXTURE_2D, rayTexture); //CPU -> GPU
			glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, rayWidth, rayHeight, GL_RGBA, GL_FLOAT, rayResult.data());
		}
		//AO (enclosed pixel)
		glViewport(0, 0, occlusionWidth, occlusionHeight);
		glBindFramebuffer(GL_FRAMEBUFFER, occlusionFBO[0]);
		ambientOcclusion.render(projectionMatrix, viewMatrix);//1/2 size ao pass
		glBindFramebuffer(GL_FRAMEBUFFER, occlusionFBO[1]);
		occlusionBlur.render(occlusionColor[0]);// smoothing

		//bloom 
		glViewport(0, 0, bloomWidth, bloomHeight);
		glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[0]);
		bright.render(sceneColor);//only bright pixels
		for (int i = 0; i < 5; i++) {//blur between textures
			blur.horizontal = 1;
			glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[1]);
			blur.render(bloomColor[0]);
			blur.horizontal = 0; //vertical
			glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[0]);
			blur.render(bloomColor[1]);
		}

		//post processing
		glBindFramebuffer(GL_FRAMEBUFFER, 0); 
		glViewport(0, 0, screenWidth, screenHeight);
		glClear(GL_COLOR_BUFFER_BIT);
		if (bloomOnly) screen.render(bloomColor[0]);
		else screen.render(sceneColor, bloomColor[0], sceneAmbient, occlusionColor[1]);//combine everything & tone mapo

		if (saveDepth) {
			std::string filename = "shadow_depth.png";
			saveDepthTexture(FBO, filename);
			std::cout << "Depth texture saved to " << filename << std::endl;
			saveDepth = false;
		}

		// FPS tracking 
		// Count number of frames over a few seconds and take average
		frames++;
		fTime += deltaTime;
		if (fTime > 2.0f) {		
			float fps = frames / fTime;
			frames = 0;
			fTime = 0;
			
			std::stringstream stream;
			stream << std::fixed << std::setprecision(2) << "Desert Journey | Frames per second (FPS): " << fps;
			glfwSetWindowTitle(window, stream.str().c_str());
		}

		// Swap buffers
		glfwSwapBuffers(window);
		glfwPollEvents();

	} // Check if the ESC key was pressed or the window was closed
	while (!glfwWindowShouldClose(window));

	// Clean up
	fox.cleanup();
	sky.cleanup();
	sand.cleanup();
	pool.cleanup();
	if (!(rayOn && rayBlend > 0.99f)) for (auto &chunk : chunkCache) { //only soft shadows if ray tracer on
		for (Building &ruin : chunk.second) {
			ruin.cleanup();
		}
	}
	beacon.cleanup();
	m.cleanup();
	treeTrunk.cleanup();
	treeLeaves.cleanup();
	tree2.cleanup();
	glDeleteProgram(buildingProgramID);  // delete once (shared by all)
	glDeleteProgram(shadowProgramID);
	for (GLuint tex : buildingTextures) {
		glDeleteTextures(1, &tex);
	}
	glDeleteFramebuffers(1, &FBO);
	glDeleteTextures(1, &shadowDepth);
	screen.cleanup();
	glDeleteFramebuffers(1, &sceneFBO);
	glDeleteTextures(1, &sceneColor);
	glDeleteTextures(1, &sceneDepth);
	glDeleteTextures(1, &sceneNormal);
	ambientOcclusion.cleanup();
	glDeleteFramebuffers(2, occlusionFBO);
	glDeleteTextures(2, occlusionColor);
	occlusionBlur.cleanup();
	glDeleteTextures(1, &sceneAmbient);
	bright.cleanup();
	blur.cleanup();
	glDeleteFramebuffers(2, bloomFBO);
	glDeleteTextures(2, bloomColor);
	glDeleteFramebuffers(1, &rayFBO);
	glDeleteTextures(1, &rayNormal);
	glDeleteTextures(1, &rayDepth);
	
	// Close OpenGL window and terminate GLFW
	glfwTerminate();

	return 0;
}

static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode)
{
	if (key == GLFW_KEY_R && action == GLFW_PRESS) // R = reset camersa
	{
		eye_center = glm::vec3(15.0f, 2.0f, 15.0f);
		foxPosition = glm::vec3(20.0f, 0.0f, 18.0f);
		viewAzimuth = -2.356f;
		viewPolar = -0.17f;
	}

	if (key == GLFW_KEY_P && action == GLFW_PRESS)
	{
		saveDepth = true;
	}

	if (key == GLFW_KEY_SPACE && action == GLFW_PRESS)
	{
		playAnimation = !playAnimation;
	}

	if (key == GLFW_KEY_C && action == GLFW_PRESS)
	{
		freeCam= !freeCam; // 3P/free roam
	}

	if (key == GLFW_KEY_T && action == GLFW_PRESS)
	{
		pauseTime = !pauseTime; // pause day (sun moevemnt)
	}

		if (key == GLFW_KEY_B && action == GLFW_PRESS)
	{
		bloomOn = !bloomOn; // bloom on/off
	}

	if (key == GLFW_KEY_V && action == GLFW_PRESS)
	{
		bloomOnly = !bloomOnly; //only bloom
	}

	if (key == GLFW_KEY_I && action == GLFW_PRESS)
	{
		occlusionOnly = !occlusionOnly; // onlyAO
	}

	if (key == GLFW_KEY_O && action == GLFW_PRESS)
	{
		occlusionOn = !occlusionOn; // AO on/off
	}

		if (key == GLFW_KEY_G && action == GLFW_PRESS)
	{
		rayOn = !rayOn; //Ray Trace on/off
	}

	if (key == GLFW_KEY_Z && (action == GLFW_PRESS || action == GLFW_REPEAT))
	{
		rayBlend = glm::max(rayBlend - 0.1f, 0.0f);
	}

	if (key == GLFW_KEY_X && (action == GLFW_PRESS || action == GLFW_REPEAT))
	{
		rayBlend = glm::min(rayBlend + 0.1f, 1.0f);
	}

	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GL_TRUE);
}

static void cursor_callback(GLFWwindow *window, double xpos, double ypos) { //lab 3 turn camera with mouse
	static double lastX = 0.0, lastY = 0.0; //prev pos
	static bool dragging = false; //currently dragging mouse 
	if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) != GLFW_PRESS) { //only react when button held
		dragging = false; 
		return;
	}
	if (!dragging) { //first movement
		lastX = xpos; // current pos = last pos
		lastY = ypos; //current pos = last pos
		dragging = true;
		return;
	}
    //how far mosue moved
	float dx = float(xpos - lastX); //x axis
	float dy = float(lastY - ypos);  //y axis
	lastX = xpos;
	lastY = ypos; //current pos = last pos

	viewAzimuth += dx * mouseSensitivity; //turn camera (x)
	viewPolar += dy * mouseSensitivity; //turn camera (y)

	// stop at straight up/down
	if (viewPolar > 1.5f) viewPolar = 1.5f;
	if (viewPolar < -1.5f) viewPolar = -1.5f;
}