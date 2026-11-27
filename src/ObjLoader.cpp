#include "ObjLoader.hpp"
#include <array>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {

struct Builder {
    Mesh mesh;
    std::map<std::array<int, 3>, unsigned> cache; // (v, vt, vn) -> index de sommet
    bool allNormals = true;
};

// Indices OBJ : 1-based, ou négatifs (relatifs à la fin). Retourne -1 si absent/invalide.
int resolve(int idx, size_t count) {
    if (idx > 0 && size_t(idx) <= count) return idx - 1;
    if (idx < 0 && size_t(-idx) <= count) return int(count) + idx;
    return -1;
}

std::array<int, 3> parseToken(const std::string& tok) {
    std::array<int, 3> idx{0, 0, 0};
    size_t start = 0;
    for (int k = 0; k < 3; ++k) {
        size_t pos = tok.find('/', start);
        std::string part = tok.substr(start, pos == std::string::npos ? std::string::npos : pos - start);
        if (!part.empty()) idx[k] = std::stoi(part);
        if (pos == std::string::npos) break;
        start = pos + 1;
    }
    return idx;
}

} // namespace

std::map<std::string, Mesh> loadOBJ(const std::string& path) {
    std::map<std::string, Mesh> result;
    std::ifstream file(path);
    if (!file) {
        std::cerr << "[OBJ] Impossible d'ouvrir " << path << "\n";
        return result;
    }

    std::vector<glm::vec3> P, N;
    std::vector<glm::vec2> T;
    std::map<std::string, Builder> builders;
    Builder* cur = &builders["default"];

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream ss(line);
        std::string prefix;
        ss >> prefix;

        if (prefix == "o" || prefix == "g") {
            std::string name;
            ss >> name;
            cur = &builders[name.empty() ? "default" : name];
        } else if (prefix == "v") {
            glm::vec3 v; ss >> v.x >> v.y >> v.z; P.push_back(v);
        } else if (prefix == "vn") {
            glm::vec3 n; ss >> n.x >> n.y >> n.z; N.push_back(n);
        } else if (prefix == "vt") {
            glm::vec2 t; ss >> t.x >> t.y;
            t.y = 1.0f - t.y; // convention OpenGL
            T.push_back(t);
        } else if (prefix == "f") {
            std::vector<unsigned> face;
            std::string tok;
            bool valid = true;
            while (ss >> tok) {
                std::array<int, 3> raw;
                try { raw = parseToken(tok); } catch (...) { valid = false; break; }
                int p = resolve(raw[0], P.size());
                int t = resolve(raw[1], T.size());
                int n = resolve(raw[2], N.size());
                if (p < 0) { valid = false; break; }

                std::array<int, 3> key{p, t, n};
                auto it = cur->cache.find(key);
                if (it == cur->cache.end()) {
                    Mesh& m = cur->mesh;
                    unsigned id = (unsigned)m.positions.size();
                    m.positions.push_back(P[p]);
                    m.uvs.push_back(t >= 0 ? T[t] : glm::vec2(0.0f));
                    m.normals.push_back(n >= 0 ? N[n] : glm::vec3(0.0f));
                    if (n < 0) cur->allNormals = false;
                    it = cur->cache.emplace(key, id).first;
                }
                face.push_back(it->second);
            }
            if (!valid || face.size() < 3) continue;
            for (size_t i = 1; i + 1 < face.size(); ++i) // triangulation en éventail
                cur->mesh.indices.insert(cur->mesh.indices.end(), {face[0], face[i], face[i + 1]});
        }
    }

    for (auto& [name, b] : builders) {
        if (b.mesh.positions.empty()) continue;
        if (!b.allNormals) b.mesh.normals.clear(); // sera recalculé à l'upload
        result.emplace(name, std::move(b.mesh));
    }
    return result;
}
