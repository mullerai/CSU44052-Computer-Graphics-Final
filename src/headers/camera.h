#pragma once

#include <glm/glm.hpp>

class Camera {
public:
    Camera();

    glm::mat4 getViewMatrix() const;

    void moveForward(float amount);
    void moveRight(float amount);
    void moveUp(float amount);

    void rotate(float yaw, float pitch);

    glm::vec3 getPosition() const;

private:
    glm::vec3 position;
    glm::vec3 front;
    glm::vec3 up;
    glm::vec3 right;
    glm::vec3 worldUp;

    float yaw;
    float pitch;

    void updateVectors();
};