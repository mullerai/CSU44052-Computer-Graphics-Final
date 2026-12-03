#include "headers/camera.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <cmath>

Camera::Camera()
    : position(0.0f, 100.0f, 400.0f),
      front(0.0f, 0.0f, 1.0f),
      up(0.0f, 1.0f, 0.0f),
      worldUp(0.0f, 1.0f, 0.0f),
      yaw(-90.0f),
      pitch(0.0f)
{
    updateVectors();
}

glm::mat4 Camera::getViewMatrix() const {
    return glm::lookAt(position, position + front, up);
}

void Camera::moveForward(float amount) {
    position += front * amount;
}

void Camera::moveRight(float amount) {
    position += right * amount;
}

void Camera::moveUp(float amount) {
    position += worldUp * amount;
}

void Camera::rotate(float yawAmount, float pitchAmount) {
    yaw += yawAmount;
    pitch += pitchAmount;

    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    updateVectors();
}

glm::vec3 Camera::getPosition() const {
    return position;
}

void Camera::updateVectors() {
    glm::vec3 direction;

    direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    direction.y = sin(glm::radians(pitch));
    direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

    front = glm::normalize(direction);
    right = glm::normalize(glm::cross(front, worldUp));
    up = glm::normalize(glm::cross(right, front));
}