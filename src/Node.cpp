#include "Node.hpp"

namespace {
void bindMap(const Shader& sh, int unit, GLuint tex, const char* useFlag) {
    sh.setBool(useFlag, tex != 0);
    if (tex) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, tex);
    }
}
} // namespace

void drawNode(const Node& node, const glm::mat4& parentModel, const glm::mat4& viewProj,
              const Shader& sh) {
    const glm::mat4 model = parentModel * node.transform.matrix();

    if (node.mesh && node.mesh->uploaded() && node.material.opacity == 1) {
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);

        const Material& m = node.material;
        sh.setMat4("uModel", model);
        sh.setMat4("uMVP", viewProj * model);
        // Matrice normale : correcte même avec une échelle non uniforme.
        sh.setMat3("uNormalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));

        sh.setVec3("uColor", m.color);
        sh.setFloat("uRoughness", m.roughness);
        sh.setFloat("uMetallic", m.metallic);
        sh.setFloat("uOpacity", node.material.opacity);
        sh.setInt("uMode", m.mode);

        sh.setInt("uAlbedoMap", 0);
        sh.setInt("uNormalMap", 1);
        sh.setInt("uRoughnessMap", 2);
        bindMap(sh, 0, m.albedoMap, "uUseAlbedoMap");
        bindMap(sh, 1, m.normalMap, "uUseNormalMap");
        bindMap(sh, 2, m.roughnessMap, "uUseRoughnessMap");
        glActiveTexture(GL_TEXTURE0);

        node.mesh->draw();
    }
    else if(node.mesh && node.mesh->uploaded()){
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glDepthMask(GL_FALSE);

        const Material& m = node.material;
        sh.setMat4("uModel", model);
        sh.setMat4("uMVP", viewProj * model);
        // Matrice normale : correcte même avec une échelle non uniforme.
        sh.setMat3("uNormalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));

        sh.setVec3("uColor", m.color);
        sh.setFloat("uRoughness", m.roughness);
        sh.setFloat("uMetallic", m.metallic);
        sh.setFloat("uOpacity", node.material.opacity);
        sh.setInt("uMode", m.mode);

        sh.setInt("uAlbedoMap", 0);
        sh.setInt("uNormalMap", 1);
        sh.setInt("uRoughnessMap", 2);
        bindMap(sh, 0, m.albedoMap, "uUseAlbedoMap");
        bindMap(sh, 1, m.normalMap, "uUseNormalMap");
        bindMap(sh, 2, m.roughnessMap, "uUseRoughnessMap");
        glActiveTexture(GL_TEXTURE0);

        node.mesh->draw();
    }

    for (const Node* child : node.children)
        if (child) drawNode(*child, model, viewProj, sh);
}
