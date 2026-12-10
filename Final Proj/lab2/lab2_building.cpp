#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <render/shader.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

#include <vector>
#include <iostream>
#define _USE_MATH_DEFINES
#include <math.h>
#include <cstdlib>
#include <ctime>

static GLFWwindow *window;
static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode);

// OpenGL camera view parameters
static glm::vec3 eye_center;
static glm::vec3 lookat(0, 0, 0);
static glm::vec3 up(0, 1, 0);

// View control 
static float viewAzimuth = 10.f; //changed slightly to avoid camera clipping
static float viewPolar = 0.f;
static float viewDistance = 400.0f;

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
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, img);
        glGenerateMipmap(GL_TEXTURE_2D);
    } else {
        std::cout << "Failed to load texture " << texture_file_path << std::endl;
    }
    stbi_image_free(img);

    return texture;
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
    scale = glm::vec3(500.0f); //big enpugh to cover buildings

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

    programID = LoadShadersFromFile("../lab2/sky.vert", "../lab2/sky.frag"); // Load skybox shaders
    if (programID == 0) {
        std::cerr << "Failed to load skybox shaders." << std::endl;
    }
    mvpMatrixID = glGetUniformLocation(programID, "MVP");
    textureSamplerID = glGetUniformLocation(programID, "textureSampler");//handler for mvp and texture sampler
    textureID = LoadTextureTileBox("../lab2/sky.png");//load texture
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

struct Building {
	glm::vec3 position;		// Position of the box 
	glm::vec3 scale;		// Size of the box in each axis
	
	
	GLfloat vertex_buffer_data[72] = {	// Vertex definition for a canonical box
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

	GLfloat color_buffer_data[72] = {
		// Front, red
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,

		// Back, yellow
		1.0f, 1.0f, 0.0f,
		1.0f, 1.0f, 0.0f,
		1.0f, 1.0f, 0.0f,
		1.0f, 1.0f, 0.0f,

		// Left, green
		0.0f, 1.0f, 0.0f, 
		0.0f, 1.0f, 0.0f,
		0.0f, 1.0f, 0.0f,
		0.0f, 1.0f, 0.0f,

		// Right, cyan
		0.0f, 1.0f, 1.0f, 
		0.0f, 1.0f, 1.0f, 
		0.0f, 1.0f, 1.0f, 
		0.0f, 1.0f, 1.0f, 

		// Top, blue
		0.0f, 0.0f, 1.0f, 
		0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f,

		// Bottom, magenta
		1.0f, 0.0f, 1.0f,
		1.0f, 0.0f, 1.0f, 
		1.0f, 0.0f, 1.0f, 
		1.0f, 0.0f, 1.0f,  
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


    // TODO: Define UV buffer data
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
		// Top - we do not want texture the top
		0.0f, 0.0f,
		0.0f, 0.0f,
		0.0f, 0.0f,
		0.0f, 0.0f,
		// Bottom - we do not want texture the bottom
		0.0f, 0.0f,
		0.0f, 0.0f,
		0.0f, 0.0f,
		0.0f, 0.0f,
	};
    // ---------------------------
    
	// OpenGL buffers
	GLuint vertexArrayID; 
	GLuint vertexBufferID; 
	GLuint indexBufferID; 
	GLuint colorBufferID;
	GLuint uvBufferID;
	GLuint textureID;

	// Shader variable IDs
	GLuint mvpMatrixID;
	GLuint textureSamplerID;
	GLuint programID;

	void initialize(glm::vec3 position, glm::vec3 scale, GLuint textureID) {
		// Define scale of the building geometry
		this->position = position;
		this->scale = scale;
		this->textureID = textureID; //added for differnt building textures

		// Create a vertex array object
		glGenVertexArrays(1, &vertexArrayID);
		glBindVertexArray(vertexArrayID);

		
		for (int face = 0; face < 4; ++face) {

			float repeatU = (face < 2 ? scale.x : scale.z) * 0.1f; //makes textures loop so its not stretched
			float repeatV = scale.y * 0.1f;

			
			for (int i = face * 4; i < face * 4 + 4; ++i) {
				uv_buffer_data[2 * i]     *= repeatU;
				uv_buffer_data[2 * i + 1] *= repeatV;
			}
		}

		// Create a vertex buffer object to store the vertex data		
		glGenBuffers(1, &vertexBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_buffer_data), vertex_buffer_data, GL_STATIC_DRAW);

		// Create a vertex buffer object to store the color data
        // TODO: 
		glGenBuffers(1, &colorBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, colorBufferID);
		glBufferData(GL_ARRAY_BUFFER, sizeof(color_buffer_data), color_buffer_data, GL_STATIC_DRAW);

		// TODO: Create a vertex buffer object to store the UV data
		// --------------------------------------------------------
		glGenBuffers(1, &uvBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
		glBufferData(GL_ARRAY_BUFFER, sizeof(uv_buffer_data), uv_buffer_data,GL_STATIC_DRAW);
        // --------------------------------------------------------

		// Create an index buffer object to store the index data that defines triangle faces
		glGenBuffers(1, &indexBufferID);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

		// Create and compile our GLSL program from the shaders
		programID = LoadShadersFromFile("../lab2/box.vert", "../lab2/box.frag");
		if (programID == 0)
		{
			std::cerr << "Failed to load shaders." << std::endl;
		}

		// Get a handle for our "MVP" uniform
		mvpMatrixID = glGetUniformLocation(programID, "MVP");

		// Get a handle for our "textureSampler" uniform
		textureSamplerID = glGetUniformLocation(programID,"textureSampler");

        // TODO: Load a texture 

        // TODO: Get a handle to texture sampler 
        // -------------------------------------
        // -------------------------------------
	}

	void render(glm::mat4 cameraMatrix) {
		glBindVertexArray(vertexArrayID); //binding for sky and grass
		glUseProgram(programID);

		glEnableVertexAttribArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

		glEnableVertexAttribArray(1);
		glBindBuffer(GL_ARRAY_BUFFER, colorBufferID);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);

		glEnableVertexAttribArray(2);
		glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, 0);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

		// TODO: Model transform 
		// -----------------------
        glm::mat4 modelMatrix = glm::mat4(1.0f);    
		modelMatrix = glm::translate(modelMatrix, position);//positioning box
        // Scale the box along each axis to make it look like a building
		modelMatrix = glm::scale(modelMatrix, scale);
        // -----------------------

		// Set model-view-projection matrix
		glm::mat4 mvp = cameraMatrix * modelMatrix;
		glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);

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
		glDeleteBuffers(1, &colorBufferID);
		glDeleteBuffers(1, &indexBufferID);
		glDeleteVertexArrays(1, &vertexArrayID);
		glDeleteBuffers(1, &uvBufferID);
		glDeleteProgram(programID);
	}
}; 

GLfloat grass_vertices[] = { //positioning
		-500.0f, 0.0f, -500.0f,
		500.0f, 0.0f,  500.0f,
		500.0f, 0.0f, -500.0f,

    
		-500.0f, 0.0f, -500.0f,
		-500.0f, 0.0f,  500.0f,
		500.0f, 0.0f,  500.0f
	};

GLfloat grass_uv[] = { //texturijng
    0.0f, 0.0f,
    1.0f, 1.0f,
    1.0f, 0.0f,

    0.0f, 0.0f,
    0.0f, 1.0f,
    1.0f, 1.0f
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

	// Open a window and create its OpenGL context
	window = glfwCreateWindow(1024, 768, "Lab 2", NULL, NULL);
	if (window == NULL)
	{
		std::cerr << "Failed to open a GLFW window." << std::endl;
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);

	// Ensure we can capture the escape key being pressed below
	glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);
	glfwSetKeyCallback(window, key_callback);

	// Load OpenGL functions, gladLoadGL returns the loaded version, 0 on error.
	int version = gladLoadGL(glfwGetProcAddress);
	if (version == 0)
	{
		std::cerr << "Failed to initialize OpenGL context." << std::endl;
		return -1;
	}

	// Background
	glClearColor(0.2f, 0.2f, 0.25f, 0.0f);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);

	Sky sky;
    sky.initialize(); //create skybox

	GLuint grassVAO, grassVBO, grassUVBO;

	glGenVertexArrays(1, &grassVAO);
	glGenBuffers(1, &grassVBO); //position
	glGenBuffers(1, &grassUVBO); //texture
	glBindVertexArray(grassVAO); 
	glBindBuffer(GL_ARRAY_BUFFER, grassVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(grass_vertices), grass_vertices, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), (void*)0);
	glEnableVertexAttribArray(0);

	glBindBuffer(GL_ARRAY_BUFFER, grassUVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(grass_uv), grass_uv, GL_STATIC_DRAW);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(GLfloat), (void*)0);
	glEnableVertexAttribArray(1);
	glBindVertexArray(0);

	//load grass image & shaders
	GLuint grassTextureID = LoadTextureTileBox("../lab2/leafy_grass_diff_4k.jpg");
	std::cout << "Grass texture ID: " << grassTextureID << std::endl;
	GLuint grassProgramID = LoadShadersFromFile("../lab2/grass.vert", "../lab2/grass.frag");

	// TODO: Create more buildings
    // ---------------------------
	std::vector<Building> buildings;
	int building[] = {16, 24, 32};
	int buildingWidths[]  = {10, 16, 24}; // possible vals random can pick from 
	int buildingHeights[] = {20, 30, 40, 60, 100}; // possible vals random can pick from 
	srand(static_cast<unsigned int>(time(nullptr))); //random is seeded differently every run
	std::vector<GLuint> textures;
	textures.push_back(LoadTextureTileBox("../lab2/facade0.jpg"));
	textures.push_back(LoadTextureTileBox("../lab2/facade1.jpg"));
	textures.push_back(LoadTextureTileBox("../lab2/facade3.jpg"));
	textures.push_back(LoadTextureTileBox("../lab2/facade4.jpg"));

	for(int i = 0; i < 30; i++){//number of buildings
		buildings.emplace_back();
		int randNum_height = buildingHeights[rand() % 5]; //use tandomiser to determine building size
		int randNum_width = buildingWidths[rand() % 3];
		int randNum = building[rand() % 3];
		float x = (i % 5) * 80.0f - 160.0f + (rand() % 40 - 10); // for positioning buildings in a grid
		float z = (i / 5) * 80.0f - 120.0f + (rand() % 40 - 10);
		GLuint randomTexture = textures[rand() % textures.size()];
		std::cout << "Building " << i << " texture ID: " << randomTexture << std::endl;
		buildings.back().initialize(
			glm::vec3(x, randNum_height, z), //position
			glm::vec3(randNum_width, randNum_height, randNum_width), randomTexture
		);
	}
	// ---------------------------

	// Camera setup
    eye_center.y = viewDistance * cos(viewPolar);
    eye_center.x = viewDistance * cos(viewAzimuth);
    eye_center.z = viewDistance * sin(viewAzimuth);

	glm::mat4 viewMatrix, projectionMatrix;
    glm::float32 FoV = 45;
	glm::float32 zNear = 0.1f; 
	glm::float32 zFar = 1000.0f;
	projectionMatrix = glm::perspective(glm::radians(FoV), 4.0f / 3.0f, zNear, zFar);

	do
	{
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		viewMatrix = glm::lookAt(eye_center, lookat, up);
		sky.render(projectionMatrix, viewMatrix, eye_center);

		//glDisable(GL_DEPTH_TEST);
		//uncomment for grass shelf
		glm::mat4 vp = projectionMatrix * viewMatrix;
		glUseProgram(grassProgramID);

		GLuint grassMVP = glGetUniformLocation(grassProgramID, "MVP");

		glUniformMatrix4fv(grassMVP, 1, GL_FALSE, &vp[0][0]);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, grassTextureID);

		GLuint grassSampler = glGetUniformLocation(
			grassProgramID, "grassTexture"
		);
		glUniform1i(grassSampler, 0);
		glBindVertexArray(grassVAO);
		glDrawArrays(GL_TRIANGLES, 0, 6); //drawing grass triangles
		glBindVertexArray(0);

		// Render the building
		for (Building& building : buildings) { //renders all 
			building.render(vp);
		}
		glEnable(GL_DEPTH_TEST);

		// Swap buffers
		glfwSwapBuffers(window);
		glfwPollEvents();

	} // Check if the ESC key was pressed or the window was closed
	while (!glfwWindowShouldClose(window));

	// Clean up
	for (Building& building : buildings) { //cleanup all buildings
		building.cleanup();
	}

	sky.cleanup();//cleanup sky 

	for (GLuint texture : textures) {
		glDeleteTextures(1, &texture);
	}

	//grass cleanup glDeleteVertexArrays(1, &grassVAO);
	glDeleteBuffers(1, &grassVBO);
	glDeleteBuffers(1, &grassUVBO);
	glDeleteTextures(1, &grassTextureID);
	glDeleteProgram(grassProgramID);

	// Close OpenGL window and terminate GLFW
	glfwTerminate();

	return 0;
}

// Is called whenever a key is pressed/released via GLFW
void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode)
{
	if (key == GLFW_KEY_R && action == GLFW_PRESS)
	{
		viewAzimuth = 0.f;
		viewPolar = 0.f;
		eye_center.y = viewDistance * cos(viewPolar);
		eye_center.x = viewDistance * cos(viewAzimuth);
		eye_center.z = viewDistance * sin(viewAzimuth);
		std::cout << "Reset." << std::endl;
	}

	if (key == GLFW_KEY_UP && (action == GLFW_REPEAT || action == GLFW_PRESS))
	{
		viewPolar -= 0.1f;
		eye_center.y = viewDistance * cos(viewPolar);
	}

	if (key == GLFW_KEY_DOWN && (action == GLFW_REPEAT || action == GLFW_PRESS))
	{
		viewPolar += 0.1f;
		eye_center.y = viewDistance * cos(viewPolar);
	}

	if (key == GLFW_KEY_LEFT && (action == GLFW_REPEAT || action == GLFW_PRESS))
	{
		viewAzimuth -= 0.1f;
		eye_center.x = viewDistance * cos(viewAzimuth);
		eye_center.z = viewDistance * sin(viewAzimuth);
	}

	if (key == GLFW_KEY_RIGHT && (action == GLFW_REPEAT || action == GLFW_PRESS))
	{
		viewAzimuth += 0.1f;
		eye_center.x = viewDistance * cos(viewAzimuth);
		eye_center.z = viewDistance * sin(viewAzimuth);
	}

	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GL_TRUE);
}
