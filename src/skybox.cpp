
#include "headers/skybox.h"

#include <glm/gtc/matrix_transform.hpp>

#include <iostream>
#include <algorithm>
#include <cstdint>

#include <stb_image.h>
#include <render/shader.h>

// Load the skybox texture
static GLuint LoadTextureSkyBox(const char* texture_file_path)
{
    int w, h, channels;

    uint8_t* img = stbi_load(
        texture_file_path,
        &w,
        &h,
        &channels,
        3
    );

    if (!img) {
        std::cout << "Failed to load texture "
                  << texture_file_path << std::endl;
        return 0;
    }

    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_NEAREST
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_NEAREST
    );

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGB,
        w,
        h,
        0,
        GL_RGB,
        GL_UNSIGNED_BYTE,
        img
    );

    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(img);

    return texture;
}


// Initialise skybox
void SkyBox::initialize(glm::vec3 position, glm::vec3 scale)
{
    this->position = position;
    this->scale = scale;

    // Vertex positions
    GLfloat vertex_buffer_data[] = {
        // Front
        -1, -1,  1,
         1, -1,  1,
         1,  1,  1,
        -1,  1,  1,

        // Back
         1, -1, -1,
        -1, -1, -1,
        -1,  1, -1,
         1,  1, -1,

        // Left
        -1, -1, -1,
        -1, -1,  1,
        -1,  1,  1,
        -1,  1, -1,

        // Right
         1, -1,  1,
         1, -1, -1,
         1,  1, -1,
         1,  1,  1,

        // Top
        -1,  1,  1,
         1,  1,  1,
         1,  1, -1,
        -1,  1, -1,

        // Bottom
        -1, -1, -1,
         1, -1, -1,
         1, -1,  1,
        -1, -1,  1
    };

    // Colour data (all white)
    GLfloat color_buffer_data[72];
    std::fill(
        color_buffer_data,
        color_buffer_data + 72,
        1.0f
    );

    // Triangle indices
    GLuint index_buffer_data[] = {
         0,  2,  1,
         0,  3,  2,

         4,  6,  5,
         4,  7,  6,

         8, 10,  9,
         8, 11, 10,

        12, 14, 13,
        12, 15, 14,

        16, 18, 17,
        16, 19, 18,

        20, 22, 21,
        20, 23, 22
    };

    // Texture coordinates
    GLfloat uv_buffer_data[] = {
        // Front
        0.25f, 2.0f / 3.0f,
        0.50f, 2.0f / 3.0f,
        0.50f, 1.0f / 3.0f,
        0.25f, 1.0f / 3.0f,

        // Back
        0.75f, 2.0f / 3.0f,
        1.00f, 2.0f / 3.0f,
        1.00f, 1.0f / 3.0f,
        0.75f, 1.0f / 3.0f,

        // Left
        0.00f, 2.0f / 3.0f,
        0.25f, 2.0f / 3.0f,
        0.25f, 1.0f / 3.0f,
        0.00f, 1.0f / 3.0f,

        // Right
        0.50f, 2.0f / 3.0f,
        0.75f, 2.0f / 3.0f,
        0.75f, 1.0f / 3.0f,
        0.50f, 1.0f / 3.0f,

        // Bottom
        0.25f, 1.0f / 3.0f,
        0.50f, 1.0f / 3.0f,
        0.50f, 0.0f,
        0.25f, 0.0f,

        // Top
        0.25f, 1.0f,
        0.50f, 1.0f,
        0.50f, 2.0f / 3.0f,
        0.25f, 2.0f / 3.0f
    };

    // Create VAO
    glGenVertexArrays(1, &vertexArrayID);
    glBindVertexArray(vertexArrayID);

    // Position buffer
    glGenBuffers(1, &vertexBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertex_buffer_data),
        vertex_buffer_data,
        GL_STATIC_DRAW
    );

    // Colour buffer
    glGenBuffers(1, &colorBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, colorBufferID);
    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(color_buffer_data),
        color_buffer_data,
        GL_STATIC_DRAW
    );

    // UV buffer
    glGenBuffers(1, &uvBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(uv_buffer_data),
        uv_buffer_data,
        GL_STATIC_DRAW
    );

    // Index buffer
    glGenBuffers(1, &indexBufferID);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        sizeof(index_buffer_data),
        index_buffer_data,
        GL_STATIC_DRAW
    );

    // Load shaders
    programID = LoadShadersFromFile(
        "../src/shader/box.vert",
        "../src/shader/box.frag"
    );

    if (programID == 0) {
        std::cerr << "Failed to load skybox shaders."
                  << std::endl;
        return;
    }

    // Get shader uniforms
    mvpMatrixID = glGetUniformLocation(programID, "MVP");

    textureSamplerID = glGetUniformLocation(
        programID,
        "textureSampler"
    );

    // Load texture
    textureID = LoadTextureSkyBox("../src/textures/sky.png");

    glBindVertexArray(0);
}


// Render skybox
void SkyBox::render(glm::mat4 cameraMatrix)
{
    glUseProgram(programID);

    glBindVertexArray(vertexArrayID);

    // Position attribute
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE, 0, nullptr
    );

    // Colour attribute
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, colorBufferID);
    glVertexAttribPointer(
        1, 3, GL_FLOAT, GL_FALSE, 0, nullptr
    );

    // UV attribute
    glEnableVertexAttribArray(2);
    glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
    glVertexAttribPointer(
        2, 2, GL_FLOAT, GL_FALSE, 0, nullptr
    );

    // Model transformation
    glm::mat4 modelMatrix(1.0f);

    modelMatrix = glm::translate(modelMatrix, position);
    modelMatrix = glm::scale(modelMatrix, scale);

    // MVP
    glm::mat4 mvp = cameraMatrix * modelMatrix;

    glUniformMatrix4fv(
        mvpMatrixID,
        1,
        GL_FALSE,
        &mvp[0][0]
    );

    // Bind texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glUniform1i(textureSamplerID, 0);

    // Draw
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

    glDrawElements(
        GL_TRIANGLES,
        36,
        GL_UNSIGNED_INT,
        nullptr
    );

    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);

    glBindVertexArray(0);
    glUseProgram(0);
}


// Clean up OpenGL resources
void SkyBox::cleanup()
{
    glDeleteBuffers(1, &vertexBufferID);
    glDeleteBuffers(1, &colorBufferID);
    glDeleteBuffers(1, &uvBufferID);
    glDeleteBuffers(1, &indexBufferID);

    glDeleteVertexArrays(1, &vertexArrayID);

    glDeleteTextures(1, &textureID);

    glDeleteProgram(programID);

    vertexArrayID = 0;
    vertexBufferID = 0;
    colorBufferID = 0;
    uvBufferID = 0;
    indexBufferID = 0;
    textureID = 0;
    programID = 0;
}

void SkyBox::updatePosition(glm::vec3 position) {
    this->position = position;
}
