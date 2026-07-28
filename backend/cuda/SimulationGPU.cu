#include<cuda_runtime.h>
#include "./headers/SimulationGPU.h"
#include "../particle.h"

__global__ void integrateKernel(float* xs,float* ys,float* vxs,float* vys,float gravity, float dt, int N){
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if(i >= N) return;

    vys[i] += gravity*dt;
    xs[i] += vxs[i]*dt;
    ys[i] += vys[i]*dt;
}

SimulationGPU::SimulationGPU(){

    Particle p = {0, 0, 0, 0};
    int offset = 5;
    for (int i = 400; i <= 1200; i += offset) {
        for (int j = -10000; j <= 800; j += offset) {
            p = {(float)i, (float)j, ((std::rand() % 200) - 100) * 0.5f, std::sin((float)std::rand())};
            particles.push_back(p);
        }
    }

    N_ = (int)particles.size();
    cudaMalloc(&d_xs, N_*sizeof(float));
    cudaMalloc(&d_ys, N_*sizeof(float));
    cudaMalloc(&d_vxs, N_*sizeof(float));
    cudaMalloc(&d_vys, N_*sizeof(float));

    std::vector<float> xs(N_), ys(N_), vxs(N_), vys(N_);
    for(int i=0; i<N_; i++){
        xs[i] = particles[i].x;
        ys[i] = particles[i].y;
        vxs[i] = particles[i].vx;
        vys[i] = particles[i].vy;
    }

    cudaMemcpy(d_xs, xs.data(), N_*sizeof(float), cudaMemcpyHostToDevice);
    cudaMemcpy(d_ys, ys.data(), N_*sizeof(float), cudaMemcpyHostToDevice);
    cudaMemcpy(d_vxs, vxs.data(), N_*sizeof(float), cudaMemcpyHostToDevice);
    cudaMemcpy(d_vys, vys.data(), N_*sizeof(float), cudaMemcpyHostToDevice);
}


SimulationGPU :: ~SimulationGPU()
{
    cudaFree(d_xs);
    cudaFree(d_ys);
    cudaFree(d_vxs);
    cudaFree(d_vys);
}

void SimulationGPU::update(float dt){
    const int block = 256;
    const int grid = (N_ + block - 1)/block;

    integrateKernel<<<grid, block>>>(d_xs, d_ys, d_vxs, d_vys, 400.0f, dt, N_);

    cudaDeviceSynchronize();

    std::vector<float> xs(N_), ys(N_), vxs(N_), vys(N_);

    cudaMemcpy(  xs.data(),d_xs , N_*sizeof(float), cudaMemcpyDeviceToHost);
    cudaMemcpy(  ys.data(),d_ys , N_*sizeof(float), cudaMemcpyDeviceToHost);
    cudaMemcpy( vxs.data(),d_vxs, N_*sizeof(float), cudaMemcpyDeviceToHost);
    cudaMemcpy( vys.data(),d_vys, N_*sizeof(float), cudaMemcpyDeviceToHost);

    for(int i=0; i<N_; i++){
        particles[i] = {xs[i], ys[i], vxs[i], vys[i]};
    }
}