#include "Camera.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>

namespace gps {

    Camera::Camera(glm::vec3 cameraPosition,
                   glm::vec3 cameraTarget,
                   glm::vec3 cameraUp) {
        this->cameraPosition = cameraPosition;
        this->cameraTarget = cameraTarget;
        this->cameraUpDirection = glm::normalize(cameraUp);
    }

    glm::mat4 Camera::getViewMatrix() {
        return glm::lookAt(
            cameraPosition,
            cameraTarget,
            cameraUpDirection
        );
    }

    void Camera::move(MOVE_DIRECTION direction, float speed) {
        glm::vec3 forward = glm::normalize(cameraTarget - cameraPosition);
        glm::vec3 right = glm::normalize(
            glm::cross(forward, cameraUpDirection)
        );
        forward.y = 0;
        right.y = 0;
        switch (direction) {
            case MOVE_FORWARD:
                cameraPosition += forward * speed;
                cameraTarget += forward * speed;
                break;

            case MOVE_BACKWARD:
                cameraPosition -= forward * speed;
                cameraTarget -= forward * speed;
                break;

            case MOVE_RIGHT:
                cameraPosition += right * speed;
                cameraTarget += right * speed;
                break;

            case MOVE_LEFT:
                cameraPosition -= right * speed;
                cameraTarget -= right * speed;
                break;

        }

        float clampedX = std::clamp(cameraPosition.x, -400.0f, 400.0f);
        float correction = clampedX - cameraPosition.x;
        cameraPosition.x += correction;
        cameraTarget.x   += correction;
    }

    void Camera::rotate(float pitch, float yaw) {
        glm::vec3 direction = glm::normalize(
            cameraTarget - cameraPosition
        );

        float distance = glm::length(cameraTarget - cameraPosition);

        float currentYaw = std::atan2(direction.z, direction.x);
        float currentPitch = std::asin(direction.y);

        currentYaw += glm::radians(yaw);
        currentPitch += glm::radians(pitch);

        const float limit = glm::radians(89.0f);
        currentPitch = std::clamp(currentPitch, -limit, limit);

        direction.x = std::cos(currentPitch) * std::cos(currentYaw);
        direction.y = std::sin(currentPitch);
        direction.z = std::cos(currentPitch) * std::sin(currentYaw);

        cameraTarget = cameraPosition + direction * distance;
    }
}