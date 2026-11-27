#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// Position / rotation (Euler, radians) / échelle.
// Ordre identique à l'ancien code : T * Rx * Ry * Rz * S.
struct Transform {
    glm::vec3 position{0.0f};
    glm::vec3 rotation{0.0f};
    glm::vec3 scale{1.0f};

    glm::mat4 matrix() const {
        return glm::translate(glm::mat4(1.0f), position)
             * glm::rotate(glm::mat4(1.0f), rotation.x, glm::vec3(1, 0, 0))
             * glm::rotate(glm::mat4(1.0f), rotation.y, glm::vec3(0, 1, 0))
             * glm::rotate(glm::mat4(1.0f), rotation.z, glm::vec3(0, 0, 1))
             * glm::scale(glm::mat4(1.0f), scale);
    }
};
