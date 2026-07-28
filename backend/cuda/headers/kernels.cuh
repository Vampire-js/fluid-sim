#pragma once
#include "../../wall.h"

extern __constant__ Wall d_walls[16*3];
extern __constant__ int d_wallCount;

__global__ void integrateKernel(float *xs, float *ys, float *vxs, float *vys, float gravity, float dt, int N);
__global__ void WallCollisionKernel(float *xs, float *ys, float *vxs, float *vys, float PARTICLE_RADIUS, float RESTITUTION, int N);
