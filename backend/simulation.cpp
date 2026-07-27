#include <cmath>
#include "simulation.h"


Simulation::Simulation()
{
    // A couple of demo particles.
    Particle p = {0,0,0,0};
    int offset = 10;
    for(int i=300; i<=500; i += offset){
        for(int j=0; j<=100; j += offset){
            p = {(float)i,(float)j,sin(rand()),sin(rand())};
            particles.push_back(p);
        }
    }
    // Demo walls: a container + one obstacle in the middle.
    walls.push_back({100,   800, 1300, 10});   // floor
   walls.push_back({1400,   0, 10, 1300}); 
   walls.push_back({100,   0, 10, 1300});
}
void Simulation::update(float dt)
{
    // 1. Integrate velocity + gravity.
    for (auto& p : particles) {
        p.vy += GRAVITY * dt;
        p.x  += p.vx * dt;
        p.y  += p.vy * dt;
    }

    // 2. Brute-force particle-particle collisions (O(n^2)).
    //    Each unordered pair is visited exactly once.
    for (size_t i = 0; i < particles.size(); ++i) {
        for (size_t j = i + 1; j < particles.size(); ++j) {
            resolveParticleCollision(particles[i], particles[j]);
        }
    }

    // 3. Resolve against static walls.
    for (auto& p : particles) {
        for (const auto& w : walls) {
            resolveWallCollision(p, w);
        }
    }
}

// Equal-mass disc vs. disc collision.
// Splits into positional correction (push them apart) and velocity
// response (reflect the relative velocity along the collision normal).
void Simulation::resolveParticleCollision(Particle& a, Particle& b)
{
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float dist2 = dx * dx + dy * dy;

    float minDist = 2.0f * PARTICLE_RADIUS;
    if (dist2 >= minDist * minDist) return; // not overlapping

    float dist = std::sqrt(dist2);
    float nx, ny;
    if (dist > 1e-6f) {
        nx = dx / dist;
        ny = dy / dist;
    } else {
        // Perfectly coincident: pick an arbitrary normal to break the tie.
        nx = 1.0f;
        ny = 0.0f;
        dist = 0.0f;
    }

    // --- Positional correction: split the overlap evenly. ---
    float overlap = 0.5f * (minDist - dist);
    a.x -= nx * overlap;
    a.y -= ny * overlap;
    b.x += nx * overlap;
    b.y += ny * overlap;

    // --- Velocity response along the normal (equal masses). ---
    float rvx = b.vx - a.vx;
    float rvy = b.vy - a.vy;
    float velAlongNormal = rvx * nx + rvy * ny;

    // Only resolve if particles are moving toward each other.
    if (velAlongNormal > 0.0f) return;

    // For equal masses the impulse magnitude is (1+e) * v_rel_n / 2 per body.
    float j = -(1.0f + RESTITUTION) * velAlongNormal * 0.5f;
    a.vx -= j * nx;
    a.vy -= j * ny;
    b.vx += j * nx;
    b.vy += j * ny;
}

// AABB vs. circle: particle treated as a disc of PARTICLE_RADIUS.
// If overlapping, push the particle out along the axis of least
// penetration and reflect the corresponding velocity component.
void Simulation::resolveWallCollision(Particle& p, const Wall& w)
{
    // Closest point on the wall AABB to the particle center.
    float cx = std::fmax(w.x, std::fmin(p.x, w.x + w.w));
    float cy = std::fmax(w.y, std::fmin(p.y, w.y + w.h));

    float dx = p.x - cx;
    float dy = p.y - cy;
    float dist2 = dx * dx + dy * dy;
    float r = PARTICLE_RADIUS;

    if (dist2 >= r * r) return; // no collision

    if (dist2 > 0.0f) {
        // Particle center is outside the wall; push out along the normal.
        float dist = std::sqrt(dist2);
        float nx = dx / dist;
        float ny = dy / dist;
        float overlap = r - dist;

        p.x += nx * overlap;
        p.y += ny * overlap;

        // Reflect velocity around the normal, scaled by restitution.
        float vn = p.vx * nx + p.vy * ny;
        if (vn < 0.0f) {
            p.vx -= (1.0f + RESTITUTION) * vn * nx;
            p.vy -= (1.0f + RESTITUTION) * vn * ny;
        }
    } else {
        // Center is inside the wall — resolve along axis of least penetration.
        float leftPen   = (p.x - w.x);
        float rightPen  = (w.x + w.w) - p.x;
        float topPen    = (p.y - w.y);
        float bottomPen = (w.y + w.h) - p.y;

        float minPen = std::fmin(std::fmin(leftPen, rightPen),
                                 std::fmin(topPen,  bottomPen));

        if (minPen == leftPen)        { p.x = w.x - r;          p.vx = -p.vx * RESTITUTION; }
        else if (minPen == rightPen)  { p.x = w.x + w.w + r;    p.vx = -p.vx * RESTITUTION; }
        else if (minPen == topPen)    { p.y = w.y - r;          p.vy = -p.vy * RESTITUTION; }
        else                          { p.y = w.y + w.h + r;    p.vy = -p.vy * RESTITUTION; }
    }
}