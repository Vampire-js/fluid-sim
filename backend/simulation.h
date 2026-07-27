#pragma once
#include <vector>
#include "particle.h"
#include "wall.h"

class Simulation{
    public:
        std::vector<Particle> particles;
        std::vector<Wall> walls;

        const float GRAVITY = 200.0f;         // px/s^2 (tune to taste)
        const float PARTICLE_RADIUS = 4.0f;
        const float RESTITUTION = 0.8f;       // bounciness [0..1]

        Simulation();
        void update(float dt);

    private:
        void resolveWallCollision(Particle& p, const Wall& w);
        void resolveParticleCollision(Particle& a, Particle& b);
};