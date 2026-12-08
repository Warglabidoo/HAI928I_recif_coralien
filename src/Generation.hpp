#include "Mesh.hpp"
#include <cstdint>
#include <glm/ext/vector_float3.hpp>
#include <iostream>
#include <random>
#include <ctime>

enum CoralType
{
    ChiliPepper,
    FireStarter
};

class Coral{

public:
    CoralType type = CoralType::ChiliPepper;

    float min_depth = 00;
    float max_depth = 100;
    float ideal_depth = 50;

    float flow = 1;

    float light = 1;
    float ideal_slope = 0.5;

    Coral() = default;
    ~Coral() = default;

    float fitness(float x, float z, TerrainParams params);
    glm::vec3 instanciate(TerrainParams params, int nb_try = 100);
};