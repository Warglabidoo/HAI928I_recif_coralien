#pragma once
#include <glm/glm.hpp>

struct GLFWwindow;

// Caméra libre (fly-cam).
//   Clavier : W/A/S/D (touches physiques : ZQSD sur AZERTY), Espace = monter, Ctrl = descendre,
//             Maj = boost.
//   Souris  : maintenir le clic droit pour regarder autour.
class Camera {
public:
    glm::vec3 position{0.0f, 30.0f, 80.0f};
    float yaw = -90.0f;   // degrés ; -90 => regarde vers -Z
    float pitch = -20.0f; // degrés
    float fov = 60.0f;    // degrés
    float nearPlane = 0.1f;
    float farPlane = 2000.0f;
    float speed = 30.0f;  // unités / seconde
    float sensitivity = 0.1f;

    // allowInput = false pour ignorer clavier/souris (ex: l'UI a le focus).
    void update(GLFWwindow* window, float dt, bool allowInput = true);

    glm::vec3 front() const;
    glm::mat4 view() const;
    glm::mat4 projection(float aspect) const;

private:
    bool looking_ = false;
    double lastX_ = 0.0, lastY_ = 0.0;
    bool firstLookFrame_ = false;
};
