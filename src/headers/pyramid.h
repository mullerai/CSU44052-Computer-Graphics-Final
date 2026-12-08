#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <tiny_gltf.h>

GLuint LoadTextureTileBox(const char* texture_file_path);

struct Pyramid {
    glm::vec3 position;
    glm::vec3 scale;

    GLfloat vertex_buffer_data[54] = {
        // Base face (bottom)
        -1.0f, -1.0f,  1.0f,  // 0
        1.0f, -1.0f,  1.0f,  // 1
        1.0f, -1.0f, -1.0f,  // 2
        -1.0f, -1.0f, -1.0f,  // 3

        // Front triangular face
        -1.0f, -1.0f,  1.0f,  // 4
        1.0f, -1.0f,  1.0f,  // 5
        0.0f,  1.5f,  0.0f,  // 6

        // Right triangular face
        1.0f, -1.0f,  1.0f,  // 7
        1.0f, -1.0f, -1.0f,  // 8
        0.0f,  1.5f,  0.0f,  // 9

        // Back triangular face
        1.0f, -1.0f, -1.0f,  // 10
        -1.0f, -1.0f, -1.0f,  // 11
        0.0f,  1.5f,  0.0f,  // 12

        // Left triangular face
        -1.0f, -1.0f, -1.0f,  // 13
        -1.0f, -1.0f,  1.0f,  // 14
        0.0f,  1.5f,  0.0f   // 15
    };

    GLfloat color_buffer_data[54] = {
        // Base - yellow
        1.0f, 1.0f, 0.0f,
        1.0f, 1.0f, 0.0f,
        1.0f, 1.0f, 0.0f,
        1.0f, 1.0f, 0.0f,

        // Front - red
        1.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 0.0f,

        // Right - green
        0.0f, 1.0f, 0.0f,
        0.0f, 1.0f, 0.0f,
        0.0f, 1.0f, 0.0f,

        // Back - blue
        0.0f, 0.0f, 1.0f,
        0.0f, 0.0f, 1.0f,
        0.0f, 0.0f, 1.0f,

        // Left - magenta
        1.0f, 0.0f, 1.0f,
        1.0f, 0.0f, 1.0f,
        1.0f, 0.0f, 1.0f
    };

    GLuint index_buffer_data[18] = {
        // Base
        0, 1, 2,
        0, 2, 3,

        // Front
        4, 5, 6,

        // Right
        7, 8, 9,

        // Back
        10, 11, 12,

        // Left
        13, 14, 15
    };

    // Each face uses the full texture once.
        GLfloat uv_buffer_data[32] = {
        // Base
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        // Front
        0.0f, 0.0f,
        1.0f, 0.0f,
        0.5f, 1.0f,

        // Right
        0.0f, 0.0f,
        1.0f, 0.0f,
        0.5f, 1.0f,

        // Back
        0.0f, 0.0f,
        1.0f, 0.0f,
        0.5f, 1.0f,

        // Left
        0.0f, 0.0f,
        1.0f, 0.0f,
        0.5f, 1.0f
    };

    GLuint vertexArrayID = 0;
    GLuint vertexBufferID = 0;
    GLuint indexBufferID = 0;
    GLuint colorBufferID = 0;
    GLuint uvBufferID = 0;
    GLuint textureID = 0;

    GLuint mvpMatrixID = 0;
    GLuint textureSamplerID = 0;
    GLuint programID = 0;

    // Pass the image path when initializing the cube.
    void initialize(glm::vec3 position, glm::vec3 scale,
                    const char* texture_file_path);

    void render(glm::mat4 cameraMatrix);
    void cleanup();
};