#include "../headers/kernels.cuh"



__constant__ Wall d_walls[16*3];
__constant__ int d_wallCount;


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
