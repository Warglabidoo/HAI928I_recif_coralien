#include "Camera.hpp"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>

glm::vec3 Camera::front() const {
    float y = glm::radians(yaw), p = glm::radians(pitch);
    return glm::normalize(glm::vec3(std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p)));
}

glm::mat4 Camera::view() const {
    return glm::lookAt(position, position + front(), glm::vec3(0, 1, 0));
}

glm::mat4 Camera::projection(float aspect) const {
    return glm::perspective(glm::radians(fov), aspect, nearPlane, farPlane);
}

void Camera::update(GLFWwindow* w, float dt, bool allowInput) {
    // --- Regard à la souris (clic droit maintenu) ---
    bool wantLook = allowInput && glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    if (wantLook && !looking_) {
        looking_ = true;
        firstLookFrame_ = true;
        glfwSetInputMode(w, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        glfwGetCursorPos(w, &lastX_, &lastY_); // évite un saut au premier frame
    } else if (!wantLook && looking_) {
        looking_ = false;
        glfwSetInputMode(w, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }
    if (looking_) {
        double x, y;
        glfwGetCursorPos(w, &x, &y);
        if (firstLookFrame_) {
            // simple capture de la référence, aucune rotation
            firstLookFrame_ = false;
        } else {
            yaw += float(x - lastX_) * sensitivity;
            pitch -= float(y - lastY_) * sensitivity;
            pitch = std::clamp(pitch, -89.0f, 89.0f);
        }
        lastX_ = x;
        lastY_ = y;
    }

    if (!allowInput) return;

    // --- Déplacement ---
    const glm::vec3 f = front();
    const glm::vec3 r = glm::normalize(glm::cross(f, glm::vec3(0, 1, 0)));
    float v = speed * dt;
    if (glfwGetKey(w, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) v *= 4.0f;

    if (glfwGetKey(w, GLFW_KEY_W) == GLFW_PRESS) position += f * v;
    if (glfwGetKey(w, GLFW_KEY_S) == GLFW_PRESS) position -= f * v;
    if (glfwGetKey(w, GLFW_KEY_D) == GLFW_PRESS) position += r * v;
    if (glfwGetKey(w, GLFW_KEY_A) == GLFW_PRESS) position -= r * v;
    if (glfwGetKey(w, GLFW_KEY_SPACE) == GLFW_PRESS) position.y += v;
    if (glfwGetKey(w, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) position.y -= v;
}
