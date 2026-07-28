#include "../headers/kernels.cuh"

__global__ void integrateKernel(float *xs, float *ys, float *vxs, float *vys, float gravity, float dt, int N)
{
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= N)
        return;

    vys[i] += gravity * dt;
    xs[i] += vxs[i] * dt;
    ys[i] += vys[i] * dt;
}
