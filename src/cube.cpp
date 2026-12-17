#include "headers/cube.h"

#include <glm/gtc/matrix_transform.hpp>
#include <render/shader.h>

#include <cstdint>
#include <iostream>

#include <stb/stb_image.h>

GLuint LoadTextureTileBox(const char* texture_file_path) {
    int w = 0;
    int h = 0;
    int channels = 0;

    uint8_t* img = stbi_load(texture_file_path, &w, &h, &channels, 3);
    if (!img) {
        std::cerr << "Failed to load texture "
                  << texture_file_path << std::endl;
        return 0;
    }

    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    // Repeat the texture when UV coordinates go outside [0, 1].
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, img);
    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(img);
    return texture;
}


void Cube::initialize(glm::vec3 position, glm::vec3 scale,
                      const char* texture_file_path) {
    this->position = position;
    this->scale = scale;

    glGenVertexArrays(1, &vertexArrayID);
    glBindVertexArray(vertexArrayID);

    // Position buffer (attribute 0).
    glGenBuffers(1, &vertexBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_buffer_data),
                 vertex_buffer_data, GL_STATIC_DRAW);

    // Colour buffer (attribute 1).
    glGenBuffers(1, &colorBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, colorBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(color_buffer_data),
                 color_buffer_data, GL_STATIC_DRAW);

    // UV buffer (attribute 2).
    glGenBuffers(1, &uvBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(uv_buffer_data),
                 uv_buffer_data, GL_STATIC_DRAW);

    // Index buffer.
    glGenBuffers(1, &indexBufferID);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data),
                 index_buffer_data, GL_STATIC_DRAW);

    programID = LoadShadersFromFile(
        "../src/shader/box.vert",
        "../src/shader/box.frag"
    );

    if (programID == 0) {
        std::cerr << "Failed to load shaders." << std::endl;
        glBindVertexArray(0);
        return;
    }

    mvpMatrixID = glGetUniformLocation(programID, "MVP");
    textureSamplerID = glGetUniformLocation(programID, "textureSampler");

    textureID = LoadTextureTileBox(texture_file_path);

    glBindVertexArray(0);
}


void Cube::render(glm::mat4 cameraMatrix) {
    if (programID == 0) {
        return;
    }

    glUseProgram(programID);
    glBindVertexArray(vertexArrayID);

    // Position attribute (location 0).
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

    // Colour attribute (location 1).
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, colorBufferID);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

    // UV attribute (location 2).
    glEnableVertexAttribArray(2);
    glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, nullptr);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

    // Apply translation, then scale.
    glm::mat4 modelMatrix(1.0f);
    modelMatrix = glm::translate(modelMatrix, position);
    modelMatrix = glm::scale(modelMatrix, scale);

    const glm::mat4 mvp = cameraMatrix * modelMatrix;
    glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);

    // The texture sampler reads from texture unit 0.
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glUniform1i(textureSamplerID, 0);

    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, nullptr);

    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);

    glBindVertexArray(0);
}


void Cube::cleanup() {
    if (vertexBufferID != 0) {
        glDeleteBuffers(1, &vertexBufferID);
        vertexBufferID = 0;
    }
    if (colorBufferID != 0) {
        glDeleteBuffers(1, &colorBufferID);
        colorBufferID = 0;
    }
    if (uvBufferID != 0) {
        glDeleteBuffers(1, &uvBufferID);
        uvBufferID = 0;
    }
    if (indexBufferID != 0) {
        glDeleteBuffers(1, &indexBufferID);
        indexBufferID = 0;
    }
    if (vertexArrayID != 0) {
        glDeleteVertexArrays(1, &vertexArrayID);
        vertexArrayID = 0;
    }
    if (textureID != 0) {
        glDeleteTextures(1, &textureID);
        textureID = 0;
    }
    if (programID != 0) {
        glDeleteProgram(programID);
        programID = 0;
    }
}