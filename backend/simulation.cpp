#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "simulation.h"

Simulation::Simulation()
{
    // Pre-size the grid once — never reallocated.
    cellHead.assign(GRID_CELLS, -1);

    // Spawn a block of particles.
    Particle p = {0, 0, 0, 0};
    int offset = 5;
    for (int i = 400; i <= 900; i += offset) {
        for (int j = -200; j <= 800; j += offset) {
            p = {(float)i, (float)j, ((std::rand() % 200) - 100) * 0.5f, std::sin((float)std::rand())};
            particles.push_back(p);
        }
    }
    nextInCell.assign(particles.size(), -1);
    std::cout << "particles = " << particles.size() << "\n";

    // Container walls.
    walls.push_back({100.f,  800.f, 1300.f, 100.f}); // floor
    walls.push_back({1000.f,   0.f,  100.f, 1300.f});// right
    walls.push_back({300.f,    0.f,  100.f, 1300.f});// left
}

// Rebuild the singly-linked lists per cell.
// O(N), zero heap allocations after startup.
void Simulation::rebuildGrid()
{
    // Grow next-list if particles were added since last frame.
    if (nextInCell.size() < particles.size())
        nextInCell.resize(particles.size());

    // Clear all heads.
    std::fill(cellHead.begin(), cellHead.end(), -1);

    const float inv = 1.0f / CELL_SIZE;
    const int   N   = (int)particles.size();

    for (int i = 0; i < N; ++i) {
        int cx = (int)(particles[i].x * inv);
        int cy = (int)(particles[i].y * inv);
        // Clamp so out-of-world particles still get bucketed.
        if (cx < 0) cx = 0; else if (cx >= GRID_W) cx = GRID_W - 1;
        if (cy < 0) cy = 0; else if (cy >= GRID_H) cy = GRID_H - 1;

        int cell        = cy * GRID_W + cx;
        nextInCell[i]   = cellHead[cell];   // push i to head of that cell's list
        cellHead[cell]  = i;
    }
}

void Simulation::update(float dt)
{
    // 1) Integrate.
    for (auto& p : particles) {
        p.vy += GRAVITY * dt;
        p.x  += p.vx * dt;
        p.y  += p.vy * dt;
    }

    // 2) Rebuild spatial grid from current positions.
    rebuildGrid();

    // 3) Collision pass: for each particle, look at its 3x3 cell neighborhood.
    //    "j > i" trick ensures each unordered pair is visited once.
    const float inv = 1.0f / CELL_SIZE;
    const int   N   = (int)particles.size();

    for (int i = 0; i < N; ++i) {
        int cx = (int)(particles[i].x * inv);
        int cy = (int)(particles[i].y * inv);
        if (cx < 0) cx = 0; else if (cx >= GRID_W) cx = GRID_W - 1;
        if (cy < 0) cy = 0; else if (cy >= GRID_H) cy = GRID_H - 1;

        int xMin = cx > 0          ? cx - 1 : 0;
        int xMax = cx < GRID_W - 1 ? cx + 1 : GRID_W - 1;
        int yMin = cy > 0          ? cy - 1 : 0;
        int yMax = cy < GRID_H - 1 ? cy + 1 : GRID_H - 1;

        for (int gy = yMin; gy <= yMax; ++gy) {
            for (int gx = xMin; gx <= xMax; ++gx) {
                int cell = gy * GRID_W + gx;
                for (int j = cellHead[cell]; j != -1; j = nextInCell[j]) {
                    if (j > i) {
                        resolveParticleCollision(particles[i], particles[j]);
                    }
                }
            }
        }
    }

    // 4) Wall collisions.
    for (auto& p : particles) {
        for (const auto& w : walls) {
            resolveWallCollision(p, w);
        }
    }
}

// Equal-mass disc vs. disc collision.
void Simulation::resolveParticleCollision(Particle& a, Particle& b)
{
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float dist2 = dx * dx + dy * dy;

    float minDist = 2.0f * PARTICLE_RADIUS;
    if (dist2 >= minDist * minDist) return;

    float dist = std::sqrt(dist2);
    float nx, ny;
    if (dist > 1e-6f) {
        nx = dx / dist;
        ny = dy / dist;
    } else {
        nx = 1.0f;
        ny = 0.0f;
        dist = 0.0f;
    }

    float overlap = 0.5f * (minDist - dist);
    a.x -= nx * overlap;
    a.y -= ny * overlap;
    b.x += nx * overlap;
    b.y += ny * overlap;

    float rvx = b.vx - a.vx;
    float rvy = b.vy - a.vy;
    float velAlongNormal = rvx * nx + rvy * ny;

    if (velAlongNormal > 0.0f) return;

    float j = -(1.0f + RESTITUTION) * velAlongNormal * 0.5f;
    a.vx -= j * nx;
    a.vy -= j * ny;
    b.vx += j * nx;
    b.vy += j * ny;
}

// AABB vs. circle wall collision.
void Simulation::resolveWallCollision(Particle& p, const Wall& w)
{
    float cx = std::fmax(w.x, std::fmin(p.x, w.x + w.w));
    float cy = std::fmax(w.y, std::fmin(p.y, w.y + w.h));

    float dx = p.x - cx;
    float dy = p.y - cy;
    float dist2 = dx * dx + dy * dy;
    float r = PARTICLE_RADIUS;

    if (dist2 >= r * r) return;

    if (dist2 > 0.0f) {
        float dist = std::sqrt(dist2);
        float nx = dx / dist;
        float ny = dy / dist;
        float overlap = r - dist;

        p.x += nx * overlap;
        p.y += ny * overlap;

        float vn = p.vx * nx + p.vy * ny;
        if (vn < 0.0f) {
            p.vx -= (1.0f + RESTITUTION) * vn * nx;
            p.vy -= (1.0f + RESTITUTION) * vn * ny;
        }
    } else {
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
