#ifndef SKY_H
#define SKY_H

#include <glad/gl.h>
#include <glm/glm.hpp>

struct Sky {
    glm::vec3 position;
    glm::vec3 scale;

    GLfloat vertex_buffer_data[72] = {
    // Front (+Z)
    -1,-1, 1,   1,-1, 1,   1, 1, 1,  -1, 1, 1,
    // Back (-Z)
     1,-1,-1,  -1,-1,-1,  -1, 1,-1,   1, 1,-1,
    // Left (-X)
    -1,-1,-1,  -1,-1, 1,  -1, 1, 1,  -1, 1,-1,
    // Right (+X)
     1,-1, 1,   1,-1,-1,   1, 1,-1,   1, 1, 1,
    // Top (+Y)
    -1, 1, 1,   1, 1, 1,   1, 1,-1,  -1, 1,-1,
    // Bottom (-Y)
    -1,-1,-1,  1,-1,-1,   1,-1, 1,  -1,-1, 1
};

GLuint index_buffer_data[36] = {
     0, 1, 2,   0, 2, 3,
     4, 5, 6,   4, 6, 7,
     8, 9,10,   8,10,11,
    12,13,14,  12,14,15,
    16,17,18,  16,18,19,
    20,21,22,  20,22,23
};

GLfloat uv_buffer_data[48];

    GLuint vertexArrayID, vertexBufferID, indexBufferID, uvBufferID;
    GLuint textureID, programID, mvpMatrixID, textureSamplerID;

    void initialize();
    void render(glm::mat4 projectionMatrix,
                glm::mat4 viewMatrix,
                glm::vec3 cameraPosition);
    void cleanup();
};

#endif