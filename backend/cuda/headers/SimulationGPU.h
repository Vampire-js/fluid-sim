#pragma once
#include <vector>
#include "../../particle.h"
#include "../../wall.h"

class SimulationGPU{
    public:
        std::vector<Particle> particles;
        std::vector<Wall> walls;

        // const float GRAVITY         = 400.0f;
        // const float PARTICLE_RADIUS = 6.f;
        // const float RESTITUTION     = 0.8f;


        // static constexpr float WORLD_W    = 1600.0f;
        // static constexpr float WORLD_H    = 1000.0f;
        // static constexpr float CELL_SIZE  = 2.0f;   
        // static constexpr int   GRID_W     = int(WORLD_W / CELL_SIZE); 
        // static constexpr int   GRID_H     = int(WORLD_H / CELL_SIZE); 
        // static constexpr int   GRID_CELLS = GRID_W * GRID_H;

        SimulationGPU();
        ~SimulationGPU();
        void update(float dt);

    private:
        float* d_xs = nullptr;
        float* d_ys = nullptr;
        float* d_vxs = nullptr;
        float* d_vys = nullptr;
        int N_ = 0;
        // void rebuildGrid();
        // void resolveWallCollision(Particle& p, const Wall& w);
        // void resolveParticleCollision(Particle& a, Particle& b);
};