#pragma once
#include <vector>
#include "particle.h"
#include "wall.h"

class Simulation{
    public:
        std::vector<Particle> particles;
        std::vector<Wall> walls;

        const float GRAVITY         = 200.0f;
        const float PARTICLE_RADIUS = 4.f;
        const float RESTITUTION     = 0.5f;

        // --- Flat grid ---
        // Cell size = 2 * PARTICLE_RADIUS = collision distance.
        // World is a fixed rectangle; anything outside is clamped
        // into the border cells for hashing purposes (walls stop it
        // from actually leaving).
        static constexpr float WORLD_W    = 1600.0f;
        static constexpr float WORLD_H    = 1000.0f;
        static constexpr float CELL_SIZE  = 5.0f;   // = 2 * PARTICLE_RADIUS
        static constexpr int   GRID_W     = int(WORLD_W / CELL_SIZE); // 320
        static constexpr int   GRID_H     = int(WORLD_H / CELL_SIZE); // 200
        static constexpr int   GRID_CELLS = GRID_W * GRID_H;

        Simulation();
        void update(float dt);

    private:
        // Singly-linked list per cell (indices into `particles`).
        //   cellHead[c]      = first particle in cell c, or -1
        //   nextInCell[i]    = next particle after i in the same cell, or -1
        std::vector<int> cellHead;
        std::vector<int> nextInCell;

        void rebuildGrid();
        void resolveWallCollision(Particle& p, const Wall& w);
        void resolveParticleCollision(Particle& a, Particle& b);
};