#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>
#include "FastNoiseLite.h"
#include <vector>

struct AABB {
    glm::vec3 min{0.0f}, max{0.0f};
    glm::vec3 center() const { return (min + max) * 0.5f; }
    glm::vec3 size() const { return max - min; }
};

struct Cell {
    float b;  // Hauteur du fond marin
    float d;  // Profondeur d'eau

    float fL = 0.f; // Flux vers la gauche, x-1
    float fR = 0.f; // Flux vers la droite, x+1
    float fT = 0.f; // Flux vers le haut, z-1
    float fB = 0.f; // Flux vers le bas, z+1

    float u = 0.f; // vitesse courant x
    float v = 0.f; // vitesse courant z

    float nbCoral = 0;
};

struct TerrainParams {
    int longueur = 300;
    int largeur = 200;

    int seed1 = 42;
    int seed2 = 43;

    float height1 = 10.f;
    float height2 = 15.f;
    float height3 = 30.f;

    float length1 = 0.25f;
    float length2 = 0.45f;
    float length3 = 0.30f;

    float sea_height = 0;

    FastNoiseLite::NoiseType noiseType1 = FastNoiseLite::NoiseType_OpenSimplex2;
    FastNoiseLite::NoiseType noiseType2 = FastNoiseLite::NoiseType_Cellular;

    std::vector<std::vector<Cell>> grid;
};
// Maillage indexé. Les données CPU sont publiques pour pouvoir être générées/modifiées
// librement ; upload() les envoie au GPU (et peut être rappelé après modification).
//
// Attributs GPU (identiques à l'ancien projet) :
//   0 position | 1 uv | 2 scalaire par sommet (hauteur, humidité, biome...) | 3 normale | 4 tangente
//
// Mesh est "move-only" : les buffers GL sont libérés dans le destructeur.
// => détruire les Mesh AVANT glfwTerminate() / destruction du contexte.
class Mesh {
public:
    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> uvs;
    std::vector<float> scalars;
    std::vector<glm::vec3> normals;
    std::vector<glm::vec3> tangents;
    std::vector<unsigned int> indices;

    Mesh() = default;
    ~Mesh();
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& o) noexcept;
    Mesh& operator=(Mesh&& o) noexcept;

    // Normales lisses (moyenne pondérée par l'aire des faces adjacentes), sommets partagés.
    void computeNormals();
    // Tangentes depuis les UV (nécessite normales) ; fallback arbitraire si UV dégénérées.
    void computeTangents();
    // hauteur du point en x,z (x et z entier pour l'instant //TODO)
    //float getHeight(int longueur, int largeur, float x, float z, TerrainParams params);

    AABB bounds() const;
    // Recentre les sommets sur l'origine de la boîte englobante, retourne l'ancien centre.
    glm::vec3 recenter();

    // Crée les buffers au premier appel, les met à jour ensuite.
    // Complète normales/tangentes/uv/scalaires manquants. Si vous modifiez `positions`
    // après un premier upload, appelez computeNormals() avant upload().
    void upload();
    void draw() const;
    void release(); // libère les ressources GL (les données CPU sont conservées)
    bool uploaded() const { return vao_ != 0; }

    // --- Générateurs ---------------------------------------------------------------
    // Grille w x d de hauteurs (row-major : heights[j*w + i], valeurs libres, typiquement [0,1]).
    // Centrée sur l'origine en XZ, y = hauteur * size.y. Le scalaire du sommet = hauteur brute.
    // uvRepeat : nombre de répétitions de texture sur toute la grille.
    static Mesh heightfield(int w, int d, const std::vector<float>& heights,
                            const glm::vec3& size, float uvRepeat = 1.0f);
    // Sphère UV avec normales analytiques (faces vers l'extérieur).
    static Mesh sphere(float radius, int segments);
    static Mesh terrain(int longueur, int largeur, double pourcentage);
    static Mesh terrainV2(TerrainParams& params);
    static Mesh mer(TerrainParams& params);

    // ------------ UTILS ------------
    static float getHeight(float x, float z, TerrainParams& params);
    static float getSlope(float x, float z, TerrainParams& params);

    static Mesh currentVectors(TerrainParams& params, float scale, int cellSize = 4);
    static void fillCell(TerrainParams& params, std::vector<std::vector<int>>& nbCoralGrid, int cellSize);
    static void waterFlow(TerrainParams& params, std::vector<std::vector<int>>& nbCoralGrid, int cellSize = 4);

private:
    GLuint vao_ = 0;
    GLuint vbo_[5] = {0, 0, 0, 0, 0};
    GLuint ebo_ = 0;
    GLsizei indexCount_ = 0;
};
