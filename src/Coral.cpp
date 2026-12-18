#include "Coral.hpp"
#include <cstdlib>
#include <cmath>
#include <glm/ext/vector_float3.hpp>
#include <stdlib.h>
#include <algorithm>
#include <iostream>
#include <random>

float coralFitness(CoralType t, float x, float z, TerrainParams& params){
    const CoralSpecies& s = speciesOf(t);
    float fit = 1;

    // ------------------ DEPTH -----------------------

    float depth = -Mesh::getHeight(x, z, params);
    if(s.min_depth > depth || s.max_depth < depth){
        return 0;
    }
    float diff = abs(depth - s.ideal_depth);
    float n = std::max(s.ideal_depth - s.min_depth, s.max_depth - s.ideal_depth);
    float depth_fit = 1 - diff/n;

    // ------------------ SLOPE -----------------------

    float slope = Mesh::getSlope(x, z, params);
    float slope_diff = abs(slope - s.ideal_slope);
    float slope_fit = std::max(0.0, 1.0 - slope_diff/20);

    fit = depth_fit * slope_fit;

    return fit;
}

glm::vec3 coralInstanciate(CoralType t, TerrainParams& params, int nb_try){
    float max_fit = 0;
    glm::vec3 max_pos = glm::vec3(0);

    for(int i = 0; i < nb_try; i++){
        float x = ((float)rand() / (float)RAND_MAX) * params.longueur;
        float z = ((float)rand() / (float)RAND_MAX) * params.largeur;
        float y = Mesh::getHeight(x, z, params);

        float fit = coralFitness(t, x, z, params);

        if(fit > max_fit){
            max_fit = fit;
            max_pos = glm::vec3(x, y, z);
        }
    }

    return max_pos;
}

void CoralColony::removeDead() {
    corals.erase(std::remove_if(corals.begin(), corals.end(),
        [](const CoralInstance& c){ return c.state == CoralState::Dead && c.age > 50; }), corals.end());
}


void CoralColony::rebuildGrid(std::vector<std::vector<int>>& grid){
    for (auto& row : grid) std::fill(row.begin(), row.end(), 0);
    for (const auto& c : corals) {
        if (c.state != CoralState::Adult && c.state != CoralState::Skeleton) continue;
        int x = (int)c.pos.x, z = (int)c.pos.z;
        if (z >= 0 && z < (int)grid.size() && x >= 0 && x < (int)grid[0].size())
            grid[z][x]++;
    }
}


void CoralColony::update(float dt, TerrainParams& params){
    float chanceLarva= 0.1f; // proba de faire une larve
    float forceCourant = 20.f;
    float ageAdulte = 50;
    float ageMort = 200;
    float coralHeight = 3.f;
    
    // age
    for (int i = 0; i< corals.size(); i++){
        CoralInstance& c = corals[i];
        if (c.state != CoralState::Juvenile && c.state != CoralState::Adult && c.state != CoralState::Dead){
            continue;
        }
        c.age += dt;
        if (c.age > ageAdulte && c.state == CoralState::Juvenile){
            c.state = CoralState::Adult;
        }
        //TODO voir pour réunir les spheres en mode Skeleton pour meilleur affichage au lieu d'avoir pleins de spheres
        if (c.age > ageMort && c.state == CoralState::Adult){
            c.state = CoralState::Skeleton;
        }
    }

    // creer une larve
    std::vector<CoralInstance> newLarva;
    for (int i = 0; i< corals.size(); i++){
        CoralInstance& c = corals[i];
        if (c.state != CoralState::Adult){
            continue;
        }
        float chance = (float)rand() / (float)RAND_MAX;
        if (chance < chanceLarva){
            CoralInstance cNew;
            cNew.state = CoralState::Larva;
            cNew.type = c.type;
            //float x = ((float)rand() / (float)RAND_MAX);
            float x = 0.75f;
            float y = ((float)rand() / (float)RAND_MAX) - 0.25f;
            float z = ((float)rand() / (float)RAND_MAX) *2 - 1.f;
            cNew.pos = c.pos;
            //TODO mieux gerer hauteur pour pas depasser de l'eau
            cNew.pos.y += coralHeight + 0.5f; 
            cNew.vel = glm::normalize(glm::vec3(x,y,z));
            newLarva.push_back(cNew);
        }
    }
    for (const auto& larva : newLarva)
        add(larva);

    // deplacement larve

    
    for (int i = 0; i< corals.size(); i++){
        CoralInstance& c = corals[i];
        if (c.state != CoralState::Larva){
            continue;
        }
        c.ageLarva += dt;
        int terrainX = (int)c.pos.x;
        int terrainZ = (int)c.pos.z;
        int gridX = terrainX / params.cellSize;
        int gridZ = terrainZ / params.cellSize;

        if (gridZ < 0 || gridZ >= (int)params.grid.size())
            continue;

        if (gridX < 0 || gridX >= (int)params.grid[gridZ].size())
            continue;
        const Cell& cel = params.grid[gridZ][gridX];
        //TODO gerer bord car pas de courant sur premieres et derniere cellule

        c.pos += dt * (c.vel * c.baseVel + (1.f - c.baseVel) * glm::vec3(cel.u,0.f, cel.v) * forceCourant);
        if (c.pos.y > params.sea_height){
            c.pos.y = params.sea_height;
        }
        c.baseVel = std::max(0.f, c.baseVel - dt * 0.02f);
        float height = Mesh::getHeight(c.pos.x, c.pos.z, params);
        //TODO hauteur suivant grille ou autre et non suivant cell
        if (c.pos.y <= height + cel.nbCoral * coralHeight && c.ageLarva > 10.f){
            //TODO pareil ici
            c.pos.y = height + cel.nbCoral * coralHeight;
            if (coralFitness(c.type, c.pos.x, c.pos.z, params) > 0.6f){ //ajuster la valeur de fit accepté
                c.state = CoralState::Juvenile;
            }else{
                c.state = CoralState::Dead;
            }
        }
    }

    
    
} 