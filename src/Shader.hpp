#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <string>
#include <unordered_map>

// Programme GLSL (vertex + fragment) avec cache des locations d'uniforms.
// load() peut être rappelé pour recharger à chaud : si la compilation échoue,
// l'ancien programme reste actif.
class Shader {
public:
    Shader() = default;
    ~Shader();
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& o) noexcept;
    Shader& operator=(Shader&& o) noexcept;

    bool load(const std::string& vertexPath, const std::string& fragmentPath);
    bool valid() const { return id_ != 0; }
    GLuint id() const { return id_; }
    void use() const { glUseProgram(id_); }

    void setInt(const std::string& name, int v) const;
    void setBool(const std::string& name, bool v) const;
    void setFloat(const std::string& name, float v) const;
    void setVec3(const std::string& name, const glm::vec3& v) const;
    void setMat3(const std::string& name, const glm::mat3& m) const;
    void setMat4(const std::string& name, const glm::mat4& m) const;

private:
    GLint location(const std::string& name) const;
    GLuint id_ = 0;
    mutable std::unordered_map<std::string, GLint> cache_;
};
