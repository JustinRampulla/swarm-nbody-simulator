// OmpBackend.cpp — OpenMP force backend: the outer particle loop is split
// across threads. Thread count comes from OMP_NUM_THREADS.
// Author: Justin Rampulla
#include "OmpBackend.h"
#include <cmath>
#include <cstddef>

void OmpBackend::computeAccelerations(const ParticleSet& p, Accelerations& acc,
                                      const ForceParams& fp)
{
    const std::ptrdiff_t n = static_cast<std::ptrdiff_t>(p.size());

    // Raw read-only pointers let each thread index the arrays directly.
    const float* x = p.x.data();
    const float* y = p.y.data();
    const float* z = p.z.data();
    const float* m = p.m.data();

    // Every i does the same work (n interactions), so a static schedule is
    // balanced and has the least overhead. Each i is written by one thread only.
#pragma omp parallel for schedule(static)
    for (std::ptrdiff_t i = 0; i < n; ++i)
    {
        const float xi = x[i], yi = y[i], zi = z[i];
        // Thread-private sums, stored once at the end, to avoid false sharing.
        float ax = 0.0f, ay = 0.0f, az = 0.0f;
        for (std::ptrdiff_t j = 0; j < n; ++j)
        {
            // The i == j term is exactly zero, so no branch is needed.
            const float dx = x[j] - xi;
            const float dy = y[j] - yi;
            const float dz = z[j] - zi;
            const float r2 = dx * dx + dy * dy + dz * dz + fp.softening2;
            const float inv = 1.0f / std::sqrt(r2);
            const float s = fp.G * m[j] * (inv * inv * inv);
            ax += s * dx;
            ay += s * dy;
            az += s * dz;
        }
        acc.ax[i] = ax;
        acc.ay[i] = ay;
        acc.az[i] = az;
    }
}
