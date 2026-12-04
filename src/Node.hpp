#pragma once
#include "Mesh.hpp"
#include "Shader.hpp"
#include "Transform.hpp"
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>

// Apparence d'un nœud. Les textures (0 = absente) ne sont PAS possédées par le matériau.
struct Material {
    glm::vec3 color{0.8f};   // sRGB, utilisé si pas de albedoMap
    float roughness = 0.6f;  // utilisé si pas de roughnessMap
    float metallic = 0.0f;
    GLuint albedoMap = 0;
    GLuint normalMap = 0;
    GLuint roughnessMap = 0;
    float opacity = 1.0;
    int mode = 0;            // 0 = PBR standard, 1 = terrain (couleur selon hauteur/pente)
};

// Nœud du graphe de scène. Ne possède ni le mesh ni ses enfants (pointeurs non-owning) :
// ils doivent survivre au nœud.
struct Node {
    Mesh* mesh = nullptr;
    Material material;
    Transform transform;
    std::vector<Node*> children;

    void addChild(Node* child) { children.push_back(child); }
};

// Dessine récursivement le nœud et ses enfants. Le shader doit être actif (shader.use()).
// Unités de texture utilisées : 0 = albedo, 1 = normal, 2 = roughness.
void drawNode(const Node& node, const glm::mat4& parentModel, const glm::mat4& viewProj,
              const Shader& shader);
