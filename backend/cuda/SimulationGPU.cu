#include<bits/stdc++.h>
#include <cuda_runtime.h>
#include "./headers/SimulationGPU.h"
#include "../particle.h"
#include "../wall.h"

__constant__ Wall d_walls[16*3];
__constant__ int d_wallCount;

__global__ void integrateKernel(float *xs, float *ys, float *vxs, float *vys, float gravity, float dt, int N)
{
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= N)
        return;

    vys[i] += gravity * dt;
    xs[i] += vxs[i] * dt;
    ys[i] += vys[i] * dt;
}

__global__ void WallCollisionKernel(float *xs, float *ys, float *vxs, float *vys, float PARTICLE_RADIUS, float RESTITUTION, int N)
{

    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= N)
        return;

    for (int j = 0; j < d_wallCount; j++)
    {
        Wall w = d_walls[j];

        float cx = std::fmax(w.x, std::fmin(xs[i], w.x + w.w));
        float cy = std::fmax(w.y, std::fmin(ys[i], w.y + w.h));

        float dx = xs[i] - cx;
        float dy = ys[i] - cy;
        float dist2 = dx * dx + dy * dy;
        float r = PARTICLE_RADIUS;

        if (dist2 >= r * r)
            continue;

        if (dist2 > 0.0f)
        {
            float dist = std::sqrt(dist2);
            float nx = dx / dist;
            float ny = dy / dist;
            float overlap = r - dist;

            xs[i] += nx * overlap;
            ys[i] += ny * overlap;

            float vn = vxs[i] * nx + vys[i] * ny;
            if (vn < 0.0f)
            {
                vxs[i] -= (1.0f + RESTITUTION) * vn * nx;
                vys[i] -= (1.0f + RESTITUTION) * vn * ny;
            }
        }
        else
        {
            float leftPen = (xs[i] - w.x);
            float rightPen = (w.x + w.w) - xs[i];
            float topPen = (ys[i] - w.y);
            float bottomPen = (w.y + w.h) - ys[i];

            float minPen = std::fmin(std::fmin(leftPen, rightPen),
                                     std::fmin(topPen, bottomPen));

            if (minPen == leftPen)
            {
                xs[i] = w.x - r;
                vxs[i] = -vxs[i] * RESTITUTION;
            }
            else if (minPen == rightPen)
            {
                xs[i] = w.x + w.w + r;
                vxs[i] = -vxs[i] * RESTITUTION;
            }
            else if (minPen == topPen)
            {
                ys[i] = w.y - r;
                vys[i] = -vys[i] * RESTITUTION;
            }
            else
            {
                ys[i] = w.y + w.h + r;
                vys[i] = -vys[i] * RESTITUTION;
            }
        }
    }
}

SimulationGPU::SimulationGPU()
{

    Particle p = {0, 0, 0, 0};
    int offset = 5;
    for (int i = 400; i <= 900; i += offset) {
        for (int j = -200; j <= 800; j += offset) {
            p = {(float)i, (float)j, ((std::rand() % 200) - 100) * 0.5f, std::sin((float)std::rand())};
            particles.push_back(p);
        }
    }

    walls.push_back({100.f,  800.f, 1300.f, 100.f}); 
    walls.push_back({1000.f,   0.f,  100.f, 1300.f});
    walls.push_back({300.f,    0.f,  100.f, 1300.f});

    int n = (int)walls.size();
    cudaMemcpyToSymbol(d_walls, walls.data(), n * sizeof(Wall));
    cudaMemcpyToSymbol(d_wallCount, &n, sizeof(int));

    N_ = (int)particles.size();
    cudaMalloc(&d_xs, N_ * sizeof(float));
    cudaMalloc(&d_ys, N_ * sizeof(float));
    cudaMalloc(&d_vxs, N_ * sizeof(float));
    cudaMalloc(&d_vys, N_ * sizeof(float));

    std::vector<float> xs(N_), ys(N_), vxs(N_), vys(N_);
    for (int i = 0; i < N_; i++)
    {
        xs[i] = particles[i].x;
        ys[i] = particles[i].y;
        vxs[i] = particles[i].vx;
        vys[i] = particles[i].vy;
    }

    cudaMemcpy(d_xs, xs.data(), N_ * sizeof(float), cudaMemcpyHostToDevice);
    cudaMemcpy(d_ys, ys.data(), N_ * sizeof(float), cudaMemcpyHostToDevice);
    cudaMemcpy(d_vxs, vxs.data(), N_ * sizeof(float), cudaMemcpyHostToDevice);
    cudaMemcpy(d_vys, vys.data(), N_ * sizeof(float), cudaMemcpyHostToDevice);
}

SimulationGPU ::~SimulationGPU()
{
    cudaFree(d_xs);
    cudaFree(d_ys);
    cudaFree(d_vxs);
    cudaFree(d_vys);
}

void SimulationGPU::update(float dt)
{
    const int block = 256;
    const int grid = (N_ + block - 1) / block;

    integrateKernel<<<grid, block>>>(d_xs, d_ys, d_vxs, d_vys, 400.0f, dt, N_);
    WallCollisionKernel<<<grid, block>>>(d_xs, d_ys, d_vxs, d_vys, PARTICLE_RADIUS, RESTITUTION, N_);
    cudaDeviceSynchronize();

    std::vector<float> xs(N_), ys(N_), vxs(N_), vys(N_);

    cudaMemcpy(xs.data(), d_xs, N_ * sizeof(float), cudaMemcpyDeviceToHost);
    cudaMemcpy(ys.data(), d_ys, N_ * sizeof(float), cudaMemcpyDeviceToHost);
    cudaMemcpy(vxs.data(), d_vxs, N_ * sizeof(float), cudaMemcpyDeviceToHost);
    cudaMemcpy(vys.data(), d_vys, N_ * sizeof(float), cudaMemcpyDeviceToHost);

    for (int i = 0; i < N_; i++)
    {
        particles[i] = {xs[i], ys[i], vxs[i], vys[i]};
    }
}

