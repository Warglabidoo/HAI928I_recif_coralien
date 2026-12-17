#pragma once

#include "Mesh.hpp"
#include "Node.hpp"
#include <glm/glm.hpp>
#include <algorithm>
#include <vector>

enum class CoralType { 
    ChiliPepper,
    FireStarter,
    Count
};

enum class CoralState {
    Larva,
    Juvenile,
    Adult,
    Skeleton,
    Dead
};

struct CoralInstance {

    CoralType type = CoralType::ChiliPepper;
    CoralState state = CoralState::Adult;

    glm::vec3  pos{0.f};
    glm::vec3  vel{0.f};
    float baseVel = 1.f;

    float age = 0.f;
    float ageLarva = 0.f;
    float growth = 0.f;
};

struct CoralSpecies {
    float min_depth = 0.f, max_depth = 100.f, ideal_depth = 50.f;
    float flow = 1.f;
    float light = 1.f;
    float ideal_slope = 0.5f;
};

inline const CoralSpecies& speciesOf(CoralType t) {
    static const CoralSpecies table[(int)CoralType::Count] = {
        /* ChiliPepper */ { 0.f, 100.f, 50.f, 1.f, 1.f, 0.5f },
        /* FireStarter */ { 0.f, 100.f, 50.f, 1.f, 1.f, 0.5f },
    };
    return table[(int)t];
}

// fonctions libres : plus besoin d'un objet Coral
float coralFitness(CoralType t, float x, float z, TerrainParams& params);
glm::vec3 coralInstanciate(CoralType t, TerrainParams& params, int nbTry = 100);


/* class CoralSpecies {
public:
    CoralType type = CoralType::ChiliPepper;

    float min_depth = 0;
    float max_depth = 100;
    float ideal_depth = 50;
    float flow = 1;
    float light = 1;
    float ideal_slope = 0.5;

    float fitness(float x, float z, TerrainParams& params);
    glm::vec3 instanciate(TerrainParams& params, int nb_try = 100);
}; */

class CoralColony {
public:
    std::vector<CoralInstance> corals;

    void add(const CoralInstance& c) { corals.push_back(c); }

    void removeDead();

    // Seuls les adultes (et éventuellement les juvéniles) influencent le courant
    void rebuildGrid(std::vector<std::vector<int>>& grid);

    void update(float dt, TerrainParams& params);   // larves, croissance, émission

};