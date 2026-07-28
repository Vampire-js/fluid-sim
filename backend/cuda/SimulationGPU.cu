#include<bits/stdc++.h>
#include <cuda_runtime.h>
#include "./headers/SimulationGPU.h"
#include "../particle.h"
#include "../wall.h"
#include "./headers/kernels.cuh"


SimulationGPU::SimulationGPU()
{

    Particle p = {0, 0, 0, 0};
    int offset = 5;
    for (int i = 400; i <= 900; i += offset) {
        for (int j = -12000; j <= 800; j += offset) {
            p = {(float)i, (float)j, ((std::rand() % 200) - 100) * 0.5f, std::sin((float)std::rand())};
            particles.push_back(p);
        }
    }

    walls.push_back({100.f,  800.f, 1300.f, 100.f}); 
    walls.push_back({1000.f,   0.f,  100.f, 1300.f});
    walls.push_back({300.f,    0.f,  100.f, 1300.f});

    int n = (int)walls.size();
    N_ = (int)particles.size();

    cudaMemcpyToSymbol(d_walls, walls.data(), n * sizeof(Wall));
    cudaMemcpyToSymbol(d_wallCount, &n, sizeof(int));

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

