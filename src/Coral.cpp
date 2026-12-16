#include "Coral.hpp"
#include <cstdlib>
#include <cmath>
#include <glm/ext/vector_float3.hpp>
#include <stdlib.h>
#include <algorithm>
#include <iostream>

float CoralSpecies::fitness(float x, float z, TerrainParams& params){
    float fit = 1;

    // ------------------ DEPTH -----------------------

    float depth = -Mesh::getHeight(x, z, params);
    if(min_depth > depth || max_depth < depth){
        return 0;
    }
    float diff = abs(depth - ideal_depth);
    float n = std::max(ideal_depth - min_depth, max_depth - ideal_depth);
    float depth_fit = 1 - diff/n;

    // ------------------ SLOPE -----------------------

    float slope = Mesh::getSlope(x, z, params);
    float slope_diff = abs(slope - ideal_slope);
    float slope_fit = std::max(0.0, 1.0 - slope_diff/20);

    fit = depth_fit * slope_fit;

    return fit;
}

glm::vec3 CoralSpecies::instanciate(TerrainParams& params, int nb_try){
    float max_fit = 0;
    glm::vec3 max_pos = glm::vec3(0);

    for(int i = 0; i < nb_try; i++){
        float x = ((float)rand() / (float)RAND_MAX) * params.longueur;
        float z = ((float)rand() / (float)RAND_MAX) * params.largeur;
        float y = Mesh::getHeight(x, z, params);

        float fit = fitness(x, z, params);

        if(fit > max_fit){
            max_fit = fit;
            max_pos = glm::vec3(x, y, z);
        }
    }

    return max_pos;
}

void CoralColony::removeDead() {
        corals.erase(std::remove_if(corals.begin(), corals.end(),
            [](const CoralInstance& c){ return c.state == CoralState::Dead; }), corals.end());
    }

// Seuls les adultes (et éventuellement les juvéniles) influencent le courant
void CoralColony::rebuildGrid(std::vector<std::vector<int>>& grid){
    for (auto& row : grid) std::fill(row.begin(), row.end(), 0);
        for (const auto& c : corals) {
            if (c.state != CoralState::Adult) continue;
            int x = (int)c.pos.x, z = (int)c.pos.z;
            if (z >= 0 && z < (int)grid.size() && x >= 0 && x < (int)grid[0].size())
                grid[z][x]++;
        }
    }