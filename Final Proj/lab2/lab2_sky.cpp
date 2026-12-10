#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "sky.h"
#include <render/shader.h>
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
static float viewAzimuth = 0.f;
static float viewPolar = 0.f;
static float viewDistance = 300.0f;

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

void Sky::initialize(){
    position = glm::vec3(0.0f);
    scale = glm::vec3(500.0f); //big enough to cover buildings

    const float e = 0.001f; //fix skybox clipping
    //Front
    uv_buffer_data[0] = 1.0f / 4.0f + e;  uv_buffer_data[1] = 2.0f / 3.0f - e;
    uv_buffer_data[2] = 2.0f / 4.0f - e;  uv_buffer_data[3] = 2.0f / 3.0f - e;
    uv_buffer_data[4] = 2.0f / 4.0f - e;  uv_buffer_data[5] = 1.0f / 3.0f + e;
    uv_buffer_data[6] = 1.0f / 4.0f + e;  uv_buffer_data[7] = 1.0f / 3.0f + e;

    // Back
    uv_buffer_data[8]  = 3.0f / 4.0f + e; uv_buffer_data[9]  = 2.0f / 3.0f - e;
    uv_buffer_data[10] = 4.0f / 4.0f - e; uv_buffer_data[11] = 2.0f / 3.0f - e;
    uv_buffer_data[12] = 4.0f / 4.0f - e; uv_buffer_data[13] = 1.0f / 3.0f + e;
    uv_buffer_data[14] = 3.0f / 4.0f + e; uv_buffer_data[15] = 1.0f / 3.0f + e;

    // Left
    uv_buffer_data[16] = 0.0f / 4.0f + e; uv_buffer_data[17] = 2.0f / 3.0f - e;
    uv_buffer_data[18] = 1.0f / 4.0f - e; uv_buffer_data[19] = 2.0f / 3.0f - e;
    uv_buffer_data[20] = 1.0f / 4.0f - e; uv_buffer_data[21] = 1.0f / 3.0f + e;
    uv_buffer_data[22] = 0.0f / 4.0f + e; uv_buffer_data[23] = 1.0f / 3.0f + e;

    // Right
    uv_buffer_data[24] = 2.0f / 4.0f + e; uv_buffer_data[25] = 2.0f / 3.0f - e;
    uv_buffer_data[26] = 3.0f / 4.0f - e; uv_buffer_data[27] = 2.0f / 3.0f - e;
    uv_buffer_data[28] = 3.0f / 4.0f - e; uv_buffer_data[29] = 1.0f / 3.0f + e;
    uv_buffer_data[30] = 2.0f / 4.0f + e; uv_buffer_data[31] = 1.0f / 3.0f + e;

    // Top 
    uv_buffer_data[32] = 1.0f / 4.0f + e; uv_buffer_data[33] = 1.0f / 3.0f - e;
    uv_buffer_data[34] = 2.0f / 4.0f - e; uv_buffer_data[35] = 1.0f / 3.0f - e;
    uv_buffer_data[36] = 2.0f / 4.0f - e; uv_buffer_data[37] = 0.0f / 3.0f + e;
    uv_buffer_data[38] = 1.0f / 4.0f + e; uv_buffer_data[39] = 0.0f / 3.0f + e;

    // Bottom
    uv_buffer_data[40] = 1.0f / 4.0f + e; uv_buffer_data[41] = 3.0f / 3.0f - e;
    uv_buffer_data[42] = 2.0f / 4.0f - e; uv_buffer_data[43] = 3.0f / 3.0f - e;
    uv_buffer_data[44] = 2.0f / 4.0f - e; uv_buffer_data[45] = 2.0f / 3.0f + e;
    uv_buffer_data[46] = 1.0f / 4.0f + e; uv_buffer_data[47] = 2.0f / 3.0f + e;
    
    // Create vertex array
    glGenVertexArrays(1, &vertexArrayID);
    glBindVertexArray(vertexArrayID);
    // Vertex buffer
    glGenBuffers(1, &vertexBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glBufferData( GL_ARRAY_BUFFER, sizeof(vertex_buffer_data), vertex_buffer_data, GL_STATIC_DRAW);
    // UV buffer
    glGenBuffers(1, &uvBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
    glBufferData( GL_ARRAY_BUFFER, sizeof(uv_buffer_data), uv_buffer_data, GL_STATIC_DRAW );
    // Index buffer
    glGenBuffers(1, &indexBufferID);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

    // Load skybox shaders
    programID = LoadShadersFromFile( "../lab2/sky.vert", "../lab2/sky.frag");

    if (programID == 0) {
        std::cerr << "Failed to load skybox shaders." << std::endl;
    }
    mvpMatrixID = glGetUniformLocation(programID, "MVP");//handler for mvp and texture sampler
    textureSamplerID = glGetUniformLocation(programID, "textureSampler");
    textureID = LoadTextureTileBox("../lab2/sky.png");// Load texture
     glBindVertexArray(0); // Unbind array
}

void Sky::render(glm::mat4 projectionMatrix, glm::mat4 viewMatrix, glm::vec3 cameraPosition)
{
    glDepthFunc(GL_LEQUAL); //no depth 
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glUseProgram(programID);

    glm::mat4 skyView = glm::mat4(glm::mat3(viewMatrix));
    glm::mat4 modelMatrix = glm::mat4(1.0f); // sky stays centred for camera
    modelMatrix = glm::scale(modelMatrix, scale);

    glm::mat4 mvp = projectionMatrix * skyView * modelMatrix; // = 1 matrix
    glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]); // send to shader 

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glUniform1i(textureSamplerID, 0);

    glBindVertexArray(vertexArrayID);

    glEnableVertexAttribArray(0); //vertex positions vec3
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glVertexAttribPointer( 0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glEnableVertexAttribArray(2); // uv cordinates vec2
    glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

    glDrawElements( GL_TRIANGLES, 36, GL_UNSIGNED_INT, (void*)0); //draw sky cube

    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(2);
    glBindVertexArray(0);
    glDepthMask(GL_TRUE);// turn depth back to normal for grass and building
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
}


void Sky::cleanup() //cleanup 
{
    glDeleteTextures(1, &textureID);
    glDeleteBuffers(1, &vertexBufferID);
    glDeleteBuffers(1, &indexBufferID);
    glDeleteBuffers(1, &uvBufferID);
    glDeleteVertexArrays(1, &vertexArrayID);
    glDeleteProgram(programID);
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
