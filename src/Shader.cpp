#include "Shader.hpp"
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>
#include <vector>

namespace {

bool readFile(const std::string& path, std::string& out) {
    std::ifstream f(path, std::ios::in);
    if (!f.is_open()) {
        std::cerr << "[Shader] Impossible d'ouvrir " << path << "\n";
        return false;
    }
    std::stringstream ss;
    ss << f.rdbuf();
    out = ss.str();
    return true;
}

GLuint compile(GLenum type, const std::string& src, const std::string& path) {
    GLuint s = glCreateShader(type);
    const char* p = src.c_str();
    glShaderSource(s, 1, &p, nullptr);
    glCompileShader(s);

    GLint ok = GL_FALSE, len = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    glGetShaderiv(s, GL_INFO_LOG_LENGTH, &len);
    if (len > 1) {
        std::vector<char> log(len);
        glGetShaderInfoLog(s, len, nullptr, log.data());
        std::cerr << "[Shader] " << path << " :\n" << log.data() << "\n";
    }
    if (!ok) {
        glDeleteShader(s);
        return 0;
    }
    return s;
}

} // namespace

Shader::~Shader() {
    if (id_) glDeleteProgram(id_);
}

Shader::Shader(Shader&& o) noexcept
    : id_(std::exchange(o.id_, 0)), cache_(std::move(o.cache_)) {}

Shader& Shader::operator=(Shader&& o) noexcept {
    if (this != &o) {
        if (id_) glDeleteProgram(id_);
        id_ = std::exchange(o.id_, 0);
        cache_ = std::move(o.cache_);
    }
    return *this;
}

bool Shader::load(const std::string& vertexPath, const std::string& fragmentPath) {
    std::string vsSrc, fsSrc;
    if (!readFile(vertexPath, vsSrc) || !readFile(fragmentPath, fsSrc)) return false;

    GLuint vs = compile(GL_VERTEX_SHADER, vsSrc, vertexPath);
    GLuint fs = compile(GL_FRAGMENT_SHADER, fsSrc, fragmentPath);
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return false;
    }

    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);

    GLint ok = GL_FALSE, len = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    glGetProgramiv(prog, GL_INFO_LOG_LENGTH, &len);
    if (len > 1) {
        std::vector<char> log(len);
        glGetProgramInfoLog(prog, len, nullptr, log.data());
        std::cerr << "[Shader] link :\n" << log.data() << "\n";
    }

    glDetachShader(prog, vs);
    glDetachShader(prog, fs);
    glDeleteShader(vs);
    glDeleteShader(fs);

    if (!ok) {
        glDeleteProgram(prog);
        return false;
    }

    if (id_) glDeleteProgram(id_);
    id_ = prog;
    cache_.clear();
    return true;
}

GLint Shader::location(const std::string& name) const {
    auto it = cache_.find(name);
    if (it != cache_.end()) return it->second;
    GLint loc = glGetUniformLocation(id_, name.c_str());
    cache_.emplace(name, loc);
    return loc; // -1 si absent : les glUniform* l'ignorent silencieusement
}

// Les setters supposent que le programme est actif (use()).
void Shader::setInt(const std::string& n, int v) const { glUniform1i(location(n), v); }
void Shader::setBool(const std::string& n, bool v) const { glUniform1i(location(n), v ? 1 : 0); }
void Shader::setFloat(const std::string& n, float v) const { glUniform1f(location(n), v); }
void Shader::setVec3(const std::string& n, const glm::vec3& v) const { glUniform3fv(location(n), 1, glm::value_ptr(v)); }
void Shader::setMat3(const std::string& n, const glm::mat3& m) const { glUniformMatrix3fv(location(n), 1, GL_FALSE, glm::value_ptr(m)); }
void Shader::setMat4(const std::string& n, const glm::mat4& m) const { glUniformMatrix4fv(location(n), 1, GL_FALSE, glm::value_ptr(m)); }
