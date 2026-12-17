
#ifndef SKYBOX_H
#define SKYBOX_H

#include <glad/gl.h>
#include <glm/glm.hpp>

struct SkyBox {
    glm::vec3 position;
    glm::vec3 scale;

    GLuint vertexArrayID = 0;
    GLuint vertexBufferID = 0;
    GLuint indexBufferID = 0;
    GLuint colorBufferID = 0;
    GLuint uvBufferID = 0;
    GLuint textureID = 0;

    GLint mvpMatrixID = -1;
    GLint textureSamplerID = -1;
    GLuint programID = 0;

    void initialize(glm::vec3 position, glm::vec3 scale);

    void render(glm::mat4 cameraMatrix);

    void updatePosition(glm::vec3 position);

    void cleanup();
};

#endif
