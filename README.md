# Fluid Simulation
Particle-based physics sandbox with a C++ backend streaming state to a browser
frontend over WebSocket. Being used as a testbed for progressively moving hot
loops from CPU to CUDA.

## Architecture

```
backend/                        frontend/
    Simulation (CPU)                Canvas 2D renderer
    SimulationGPU (CUDA)  ─── WS ──►  binary protocol:
    WebSocketServer                     0x01 = particles (x, y, vx, vy)
                                        0x02 = walls     (x, y, w, h)
```

- Physics step is decoupled from broadcast rate.
- Walls are sent once on client connect; particles stream every tick.

## Progress

### V0: CPU rigid-disc sim

- Naïve O(n²) particle-particle collisions, AABB walls, semi-implicit Euler.
- Optimised with a **flat spatial hash grid** (cell size = 2×radius, singly-linked
  list per cell, zero heap allocs per frame after startup).
- ~1.5–1.8M particles at ~30 fps (rigid discs).

### V1: CUDA port, stage-by-stage

Migration order deliberately picked so each stage is independently verifiable:

- ✅ **Stage 0** : CMake set up for mixed C++/CUDA (`LANGUAGES CXX CUDA`,
  separable compilation, arch 89).
- ✅ **Stage 1** : CPU `SimulationGPU` class refactored to SoA
  (`vector<float> xs, ys, vxs, vys`), no CUDA yet. Same output as CPU version.
- ✅ **Stage 2** : Gravity + integrate kernel on GPU. `cudaMalloc` at startup,
  H→D once, D→H each broadcast.
- ✅ **Stage 3** : Walls moved to GPU:
    - `__constant__ Wall d_walls[16]` : uploaded once via
      `cudaMemcpyToSymbol`, broadcast to every thread.
    - Wall collision kernel: one thread per particle, iterates walls in a loop.
    - Particle/wall state now persists in VRAM across frames; CPU only pulls
      a snapshot at broadcast time.
- ◻ **Stage 4** : Hashgrid on GPU (sort-based).
    Plan: cell-index kernel → `thrust::sort_by_key` → cellStart/cellEnd
    build kernel.
- ◻ **Stage 5** : Collision kernel using the GPU hashgrid.
- ◻ **Stage 6** : Profile with `nsys` / `ncu`, tune block size, revisit shared
  memory for the collision kernel.

### Layout

```
backend/cuda/
    headers/
        SimulationGPU.h     : plain C++ interface (main.cpp uses this)
        kernels.cuh         : kernel decls + extern __constant__ decls
    SimulationGPU.cu        : class methods (ctor / update / dtor)
    kernels/
        integrate.cu        : integrateKernel
        wall.cu             : wallCollisionKernel, defines d_walls / d_wallCount
        (upcoming) hashgrid.cu, collision.cu
```

## Build

```bash
cd backend
bash ./build.sh
```

## Frontend:

```bash
cd frontend
npm install
npm run dev
```
