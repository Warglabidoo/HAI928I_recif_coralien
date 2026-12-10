#include "Mesh.hpp"
#include <algorithm>
#include <cmath>
#include <glm/gtc/constants.hpp>
#include <iostream>
#include <limits>
#include <utility>

// ---------------------------------------------------------------------------------
// Cycle de vie
// ---------------------------------------------------------------------------------
Mesh::~Mesh() { release(); }

Mesh::Mesh(Mesh&& o) noexcept
    : positions(std::move(o.positions)), uvs(std::move(o.uvs)), scalars(std::move(o.scalars)),
      normals(std::move(o.normals)), tangents(std::move(o.tangents)), indices(std::move(o.indices)),
      vao_(std::exchange(o.vao_, 0)), ebo_(std::exchange(o.ebo_, 0)),
      indexCount_(std::exchange(o.indexCount_, 0)) {
    for (int i = 0; i < 5; ++i) vbo_[i] = std::exchange(o.vbo_[i], 0);
}

Mesh& Mesh::operator=(Mesh&& o) noexcept {
    if (this != &o) {
        release();
        positions = std::move(o.positions);
        uvs = std::move(o.uvs);
        scalars = std::move(o.scalars);
        normals = std::move(o.normals);
        tangents = std::move(o.tangents);
        indices = std::move(o.indices);
        vao_ = std::exchange(o.vao_, 0);
        ebo_ = std::exchange(o.ebo_, 0);
        indexCount_ = std::exchange(o.indexCount_, 0);
        for (int i = 0; i < 5; ++i) vbo_[i] = std::exchange(o.vbo_[i], 0);
    }
    return *this;
}

void Mesh::release() {
    if (vao_) {
        glDeleteBuffers(5, vbo_);
        glDeleteBuffers(1, &ebo_);
        glDeleteVertexArrays(1, &vao_);
    }
    vao_ = 0;
    ebo_ = 0;
    indexCount_ = 0;
    for (auto& b : vbo_) b = 0;
}

// ---------------------------------------------------------------------------------
// Calculs géométriques
// ---------------------------------------------------------------------------------
void Mesh::computeNormals() {
    normals.assign(positions.size(), glm::vec3(0.0f));

    for (size_t i = 0; i + 2 < indices.size(); i += 3) {
        unsigned a = indices[i], b = indices[i + 1], c = indices[i + 2];
        // Produit vectoriel non normalisé = pondération par l'aire.
        glm::vec3 fn = glm::cross(positions[b] - positions[a], positions[c] - positions[a]);
        normals[a] += fn;
        normals[b] += fn;
        normals[c] += fn;
    }
    for (auto& n : normals) {
        float len2 = glm::dot(n, n);
        n = len2 > 1e-20f ? n / std::sqrt(len2) : glm::vec3(0.0f, 1.0f, 0.0f);
    }
}

void Mesh::computeTangents() {
    if (normals.size() != positions.size()) computeNormals();
    tangents.assign(positions.size(), glm::vec3(0.0f));

    if (uvs.size() == positions.size()) {
        for (size_t i = 0; i + 2 < indices.size(); i += 3) {
            unsigned i0 = indices[i], i1 = indices[i + 1], i2 = indices[i + 2];
            glm::vec3 e1 = positions[i1] - positions[i0];
            glm::vec3 e2 = positions[i2] - positions[i0];
            glm::vec2 d1 = uvs[i1] - uvs[i0];
            glm::vec2 d2 = uvs[i2] - uvs[i0];

            float denom = d1.x * d2.y - d2.x * d1.y;
            if (std::fabs(denom) < 1e-12f) continue;
            float f = 1.0f / denom;
            glm::vec3 t = f * (d2.y * e1 - d1.y * e2);
            tangents[i0] += t;
            tangents[i1] += t;
            tangents[i2] += t;
        }
    }

    // Gram-Schmidt contre la normale, puis normalisation.
    for (size_t i = 0; i < tangents.size(); ++i) {
        const glm::vec3& n = normals[i];
        glm::vec3 t = tangents[i] - glm::dot(tangents[i], n) * n;
        if (glm::dot(t, t) < 1e-12f) {
            // Fallback : n'importe quel vecteur perpendiculaire à n.
            glm::vec3 ref = std::fabs(n.y) < 0.99f ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
            t = glm::cross(ref, n);
        }
        tangents[i] = glm::normalize(t);
    }
}

AABB Mesh::bounds() const {
    if (positions.empty()) return {};
    AABB box{glm::vec3(std::numeric_limits<float>::max()),
             glm::vec3(std::numeric_limits<float>::lowest())};
    for (const auto& p : positions) {
        box.min = glm::min(box.min, p);
        box.max = glm::max(box.max, p);
    }
    return box;
}

glm::vec3 Mesh::recenter() {
    glm::vec3 c = bounds().center();
    for (auto& p : positions) p -= c;
    return c;
}

// ---------------------------------------------------------------------------------
// GPU
// ---------------------------------------------------------------------------------
void Mesh::upload() {
    const size_t n = positions.size();
    if (n == 0 || indices.empty()) return;

    if (uvs.size() != n) uvs.assign(n, glm::vec2(0.0f));
    if (scalars.size() != n) scalars.assign(n, 0.0f);
    if (normals.size() != n) computeNormals();
    if (tangents.size() != n) computeTangents();

    if (!vao_) {
        glGenVertexArrays(1, &vao_);
        glGenBuffers(5, vbo_);
        glGenBuffers(1, &ebo_);
    }
    glBindVertexArray(vao_);

    auto fill = [&](int slot, GLuint location, GLint components, const void* data, size_t bytes) {
        glBindBuffer(GL_ARRAY_BUFFER, vbo_[slot]);
        glBufferData(GL_ARRAY_BUFFER, bytes, data, GL_STATIC_DRAW);
        glEnableVertexAttribArray(location);
        glVertexAttribPointer(location, components, GL_FLOAT, GL_FALSE, 0, nullptr);
    };
    fill(0, 0, 3, positions.data(), n * sizeof(glm::vec3));
    fill(1, 1, 2, uvs.data(), n * sizeof(glm::vec2));
    fill(2, 2, 1, scalars.data(), n * sizeof(float));
    fill(3, 3, 3, normals.data(), n * sizeof(glm::vec3));
    fill(4, 4, 3, tangents.data(), n * sizeof(glm::vec3));

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_); // lié au VAO
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(),
                 GL_STATIC_DRAW);

    glBindVertexArray(0);
    indexCount_ = (GLsizei)indices.size();
}

void Mesh::draw() const {
    if (!vao_) return;
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

// ---------------------------------------------------------------------------------
// Générateurs
// ---------------------------------------------------------------------------------
Mesh Mesh::heightfield(int w, int d, const std::vector<float>& heights, const glm::vec3& size,
                       float uvRepeat) {
    Mesh m;
    if (w < 2 || d < 2 || heights.size() != size_t(w) * size_t(d)) return m;

    m.positions.reserve(size_t(w) * d);
    m.uvs.reserve(size_t(w) * d);
    m.scalars.reserve(size_t(w) * d);

    for (int j = 0; j < d; ++j) {
        for (int i = 0; i < w; ++i) {
            float u = float(i) / float(w - 1);
            float v = float(j) / float(d - 1);
            float h = heights[size_t(j) * w + i];
            m.positions.emplace_back((u - 0.5f) * size.x, h * size.y, (v - 0.5f) * size.z);
            m.uvs.emplace_back(u * uvRepeat, v * uvRepeat);
            m.scalars.push_back(h);
        }
    }

    m.indices.reserve(size_t(w - 1) * (d - 1) * 6);
    for (int j = 0; j < d - 1; ++j) {
        for (int i = 0; i < w - 1; ++i) {
            unsigned v00 = j * w + i, v10 = v00 + 1;
            unsigned v01 = (j + 1) * w + i, v11 = v01 + 1;
            // Sens anti-horaire vu de dessus (+Y) => normales vers le haut.
            m.indices.insert(m.indices.end(), {v00, v11, v10, v00, v01, v11});
        }
    }

    m.computeNormals();
    m.computeTangents();
    return m;
}

Mesh Mesh::sphere(float radius, int segments) {
    Mesh m;
    segments = std::max(segments, 3);
    const int stride = segments + 1;

    for (int j = 0; j <= segments; ++j) {
        float v = float(j) / segments;
        float theta = v * glm::pi<float>();
        for (int i = 0; i <= segments; ++i) {
            float u = float(i) / segments;
            float phi = u * glm::two_pi<float>();
            glm::vec3 n(std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi));
            m.positions.push_back(n * radius);
            m.normals.push_back(n);
            m.uvs.emplace_back(u, v);
            m.scalars.push_back(0.0f);
        }
    }
    for (int j = 0; j < segments; ++j) {
        for (int i = 0; i < segments; ++i) {
            unsigned first = j * stride + i, second = first + stride;
            m.indices.insert(m.indices.end(), {first, first + 1, second, second, first + 1, second + 1});
        }
    }
    m.computeTangents();
    return m;
}

Mesh Mesh::terrain(int longueur, int largeur, double pourcentage){

    FastNoiseLite noise;
    noise.SetNoiseType(FastNoiseLite::NoiseType_Cellular);

    FastNoiseLite noise2;
    noise2.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);

    // Gather noise data
    std::vector<std::vector<float>> noiseData(largeur, std::vector<float>(longueur));
    std::vector<std::vector<float>> noiseData2(largeur, std::vector<float>(longueur));

    for (int y = 0; y < largeur; y++)
    {
        for (int x = 0; x < longueur; x++)
        {
            noiseData[y][x] = noise.GetNoise((float)x, (float)y) * 2;
            noiseData2[y][x] = noise2.GetNoise((float)x, (float)y);
        }
    }


    Mesh m;
        for(unsigned int i = 0; i < longueur; i++){
            for(unsigned int j = 0; j < largeur; j++){
                
                //m.positions.push_back(glm::vec3((float) i - (float)longueur/2.f, (((float) i - (float)longueur/2) - 0.5) * pourcentage, ((float) j - (float) largeur/2.)));
                m.positions.push_back(glm::vec3((float) i - (float)longueur/2.f, (((float) i - (float)longueur/2) - 0.5) * pourcentage + noiseData[j][i] * 10 + noiseData2[j][i] * 3, ((float) j - (float) largeur/2.)));

                m.uvs.emplace_back(
                    (float)i / (longueur - 1),
                        (float)j / (largeur - 1));
                //TODO
                m.normals.push_back(glm::vec3(0,1,0));
                m.scalars.push_back(0.0f);
            }
    }

    for(unsigned int i = 0; i < longueur - 1; i++){
        for(unsigned int j = 0; j < largeur - 1; j++){
            //triangles.push_back({j * longueur + i, j * longueur + i + 1, (j + 1) * longueur + i + 1});

            m.indices.push_back(j * longueur + i);
            m.indices.push_back(j * longueur + i + 1);
            m.indices.push_back((j + 1) * longueur + i + 1);

            //triangles.push_back({j * longueur + i, (j + 1) * longueur + i, (j + 1) * longueur + i + 1});
            
            m.indices.push_back(j * longueur + i);
            m.indices.push_back((j + 1) * longueur + i + 1);
            m.indices.push_back((j + 1) * longueur + i);
        }
    }
    m.computeNormals();
    m.computeTangents();
    m.upload();
    return m;
}

float cosineComplete(float t, float height)
{
    return -height * 0.5f * (1.0f - cos(t * 2.0f * glm::pi<float>()));
}

float cosineDescent(float t, float depth)
{
    return -depth * 0.5f * (1.0f - cos(t * glm::pi<float>()));
}

float Mesh::getHeight(float x, float z, TerrainParams& params){
    if (params.longueur < 2 || params.largeur < 2)
        return 0;

    FastNoiseLite noise;
    noise.SetNoiseType(params.noiseType1);
    noise.SetSeed(params.seed1);

    FastNoiseLite noise2;
    noise2.SetNoiseType(params.noiseType2);
    noise2.SetSeed(params.seed2);
    //noise2.SetFrequency(0.015f);
    //noise2.SetFractalType(FastNoiseLite::FractalType_FBm);
    //noise2.SetFractalOctaves(2);
    float vnoise1 = noise.GetNoise((float)x, (float)z) * 2;
    float vnoise2 = noise2.GetNoise((float)x, (float)z);

    // Position normalisée sur la longueur
    float t = (float)x / (params.longueur - 1);
    float height;
    if (t < params.length1){
        float localT = t / params.length1;
        height = cosineComplete(localT, params.height1);
    }else if (t < params.length1 + params.length2){
        float localT = (t - params.length1) / params.length2;
        height = cosineComplete(localT, params.height2);
    }else{
        float localT = (t - params.length1 - params.length2) / params.length3;
        height = cosineDescent(localT, params.height3);
    }
    
    height = height + vnoise1 * 5 + vnoise2 * 5;

    return height;
}

float Mesh::getSlope(float x, float z, TerrainParams& params) {
    float step = 0.01f;

    float h = getHeight(x, z, params);
    float hx = getHeight(x + step, z, params);
    float hz = getHeight(x, z + step, params);

    float dx = (hx - h) / step;
    float dz = (hz - h) / step;

    float slope = sqrt(dx * dx + dz * dz);

    return slope;
}

Mesh Mesh::terrainV2(TerrainParams& params)
{
    Mesh m;

    for (int z = 0; z < params.largeur; z++)
    {
        for (int x = 0; x < params.longueur; x++){
            float height = Mesh::getHeight(x, z, params);

            m.positions.emplace_back(
                x,
                height,
                z
            );

            m.uvs.emplace_back(
                (float)x / (params.longueur - 1),
                (float)z / (params.largeur - 1)
            );

            m.normals.emplace_back(0, 1, 0);
            m.scalars.push_back(0.f);
        }
    }

    // Indices
    for (int z = 0; z < params.largeur - 1; z++)
    {
        for (int x = 0; x < params.longueur - 1; x++)
        {
            unsigned int a = z * params.longueur + x;
            unsigned int b = a + 1;
            unsigned int c = (z + 1) * params.longueur + x;
            unsigned int d = c + 1;

            m.indices.push_back(a);
            m.indices.push_back(b);
            m.indices.push_back(d);

            m.indices.push_back(a);
            m.indices.push_back(d);
            m.indices.push_back(c);
        }
    }

    m.computeNormals();
    m.computeTangents();
    m.upload();

    return m;
}

Mesh Mesh::mer(TerrainParams& params){
    Mesh m;

    m.positions.emplace_back(
        0,
        params.sea_height,
        0
    );

    m.positions.emplace_back(
        params.longueur,
        params.sea_height,
        0
    );

    m.positions.emplace_back(
        params.longueur,
        params.sea_height,
        params.largeur
    );

    m.positions.emplace_back(
        0,
        params.sea_height,
        params.largeur
    );

    m.indices.push_back(0);
    m.indices.push_back(1);
    m.indices.push_back(2);

    m.indices.push_back(2);
    m.indices.push_back(3);
    m.indices.push_back(0);

    m.computeNormals();
    m.computeTangents();
    m.upload();

    return m;
}

//------------------Water Flow ----------------------

Mesh Mesh::currentVectors(TerrainParams& params, float scale){
    Mesh m;
    std::cout << "debut fleches " << std::endl;
    for (int z = 1; z < params.largeur - 1; z += 5) {
        for (int x = 1; x < params.longueur - 1; x += 5) {

            const Cell& cell = params.grid[z][x];

            // Vecteur dans le plan XZ.
            glm::vec2 dir(cell.u, cell.v);

            float speed = glm::length(dir);

            if (speed < 0.0001f)
                continue;

            dir = glm::normalize(dir);

            // Perpendiculaire au vecteur.
            glm::vec2 side(-dir.y, dir.x);

            // Position au centre de la cellule.
            glm::vec3 start(
                x + 0.5f,
                cell.b + 0.15f,
                z + 0.5f
            );

            // Longueur de la flèche.
            float length = speed * scale;
            length = std::clamp(length, 0.3f, 25.0f);

            float shaftWidth = 0.07f;
            float headWidth = 0.22f;
            float headLength = length * 0.3f;

            glm::vec2 end2 = glm::vec2(start.x, start.z) + dir * length;
            glm::vec2 baseHead2 = end2 - dir * headLength;

            glm::vec2 p0 = glm::vec2(start.x, start.z);
            glm::vec2 p1 = p0 + side * shaftWidth;
            glm::vec2 p2 = baseHead2 + side * shaftWidth;
            glm::vec2 p3 = baseHead2 + side * headWidth;
            glm::vec2 p4 = end2;
            glm::vec2 p5 = baseHead2 - side * headWidth;
            glm::vec2 p6 = baseHead2 - side * shaftWidth;
            glm::vec2 p7 = p0 - side * shaftWidth;

            std::vector<glm::vec2> points = {
                p0, p1, p2, p3, p4, p5, p6, p7
            };

            unsigned int offset = static_cast<unsigned int>(m.positions.size());

            for (const auto& p : points) {
                m.positions.emplace_back(p.x, start.y, p.y);
                m.uvs.emplace_back(0.0f, 0.0f);
                m.normals.emplace_back(0.0f, 1.0f, 0.0f);
                m.scalars.push_back(speed);
            }

            // Triangulation de la flèche.
            m.indices.insert(m.indices.end(), {
                offset + 0, offset + 1, offset + 2,
                offset + 0, offset + 2, offset + 6,
                offset + 6, offset + 2, offset + 3,
                offset + 6, offset + 3, offset + 5,
                offset + 3, offset + 4, offset + 5
            });
        }
    }

    m.computeNormals();
    m.computeTangents();
    std::cout << "Mesh fleches all fine normalement" << std::endl;
    return m;
}

void Mesh::fillCell(TerrainParams& params){

    for (int z = 0; z < params.largeur; z++){
        for (int x = 0; x < params.longueur; x++){
            params.grid[z][x].b = Mesh::getHeight(x, z, params);
            params.grid[z][x].d = std::max(0.f, params.sea_height - params.grid[z][x].b);
        }
    }
}


void Mesh::waterFlow(TerrainParams& params){
    params.grid.assign(params.largeur, std::vector<Cell>(params.longueur));

    fillCell(params);
    auto& G = params.grid;
    float gravity = 9.81f;
    float pipeLength = 1.0f;
    float pipeArea = 1.0f;
    float deltaTime = 0.02f;
    float alpha = 0.05f;

    auto H = [&](int z, int x){ return G[z][x].b + G[z][x].d + alpha * x; };
    std::vector<std::vector<float>> d0(params.largeur, std::vector<float>(params.longueur));


    for (int z = 0; z < params.largeur; z++){
        for (int x = 0; x < params.longueur; x++){
            d0[z][x] = G[z][x].d;
        }
    }
    const float damping = 0.98f;


    for (int i = 0; i < 500; i++){
        for (int z = 1; z < params.largeur - 1; z++){
            for (int x = 1; x < params.longueur - 1; x++){
                Cell& c = G[z][x];
                if (c.d <= 0.f) { c.fL = c.fR = c.fT = c.fB = 0.f; continue; }

                float h = H(z, x);

                float HL = H(z, x-1);
                float deltaHL = h - HL;
                c.fL = std::max(0.0f, c.fL + deltaTime * pipeArea * gravity * deltaHL / pipeLength);

                float HR = H(z, x +1);
                float deltaHR = h - HR;
                c.fR = std::max(0.0f, c.fR + deltaTime * pipeArea * gravity * deltaHR / pipeLength);

                float HT = H(z-1, x);
                float deltaHT = h - HT;
                c.fT = std::max(0.0f, c.fT + deltaTime * pipeArea * gravity * deltaHT / pipeLength);

                float HB = H(z+1,x);
                float deltaHB = h - HB;
                c.fB = std::max(0.0f, c.fB + deltaTime * pipeArea * gravity * deltaHB / pipeLength);

                
                float sumFlow = c.fL + c.fR + c.fT + c.fB;
                float requestedVolume = sumFlow * deltaTime;
                float K = 1.0f;

                if (requestedVolume > 0.0f) {
                    K = std::min(1.0f, c.d / requestedVolume);
                }

                c.fL *= K * damping;
                c.fR *= K * damping;
                c.fT *= K * damping;
                c.fB *= K * damping;

                if (z == 1)                  c.fT = 0.f;
                if (z == params.largeur - 2) c.fB = 0.f;
                if (x == 1)                  c.fL = 0.f;

            }
        }
        for (int z = 1; z < params.largeur - 1; z++){
            for (int x = 1; x < params.longueur - 1; x++){
                Cell& c = G[z][x];
                Cell& c_top = G[z-1][x];
                Cell& c_bot = G[z+1][x];
                Cell& c_left = G[z][x-1];
                Cell& c_right = G[z][x+1];
                float deltaVolume = deltaTime * (c_left.fR + c_right.fL + c_top.fB + c_bot.fT - (c.fR + c.fL + c.fT + c.fB));

                c.d = std::max(0.f, c.d + deltaVolume);
            }
        }
        for (int z = 1; z < params.largeur - 1; z++){
            G[z][params.longueur - 2].d = d0[z][params.longueur - 2];
        }
    }
    for (int z = 1; z < params.largeur - 1; z++){
        for (int x = 1; x < params.longueur - 1; x++){

            Cell& cell = G[z][x];

            if (cell.d <= 0.05f) {
                cell.u = 0.f;
                cell.v = 0.f;
                continue;
            }

            float dm = std::max(cell.d, 0.5f);

            float deltaWX = G[z][x-1].fR - cell.fL + cell.fR - G[z][x+1].fL;

            cell.u = 0.5f * deltaWX / dm;

            float deltaWY = G[z-1][x].fB - cell.fT + cell.fB - G[z+1][x].fT;

            cell.v = 0.5f * deltaWY / dm;
            //std::cout << " x : " << x << " z : " << z << " u : " << cell.u << " v : " << cell.v << std::endl;
        }
    }
    int z = params.largeur / 2;

    /* for (int x = 0; x < params.longueur; x += 10) {
        const Cell& c = G[z][x];

        std::cout
            << "x=" << x
            << " b=" << c.b
            << " d=" << c.d
            << " u=" << c.u
            << " v=" << c.v
            << std::endl;
    } */
    
    
    std::cout << "calcul waterFlow all fine normalement" << std::endl;
}