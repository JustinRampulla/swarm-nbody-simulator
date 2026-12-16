// SerialBackend.cpp — reference single-threaded O(N^2) force computation.
// © 2026 Jeff Hurley · Georgia Institute of Technology. All rights reserved.
// Provided solely for students enrolled in ECE 4122/6122. Redistribution prohibited.
#include "SerialBackend.h"
#include <cmath>

void SerialBackend::computeAccelerations(const ParticleSet& p, Accelerations& acc,
                                         const ForceParams& fp)
{
    const std::size_t n = p.size();
    for (std::size_t i = 0; i < n; ++i)
    {
        const float xi = p.x[i], yi = p.y[i], zi = p.z[i];
        float ax = 0.0f, ay = 0.0f, az = 0.0f;
        for (std::size_t j = 0; j < n; ++j)
        {
            // The i == j term contributes exactly zero (dx = dy = dz = 0), so no
            // branch is needed. Keeping the loop branch-free is what makes the
            // OpenMP and CUDA versions straightforward.
            const float dx = p.x[j] - xi;
            const float dy = p.y[j] - yi;
            const float dz = p.z[j] - zi;
            const float r2 = dx * dx + dy * dy + dz * dz + fp.softening2;
            const float inv = 1.0f / std::sqrt(r2);
            const float inv3 = inv * inv * inv;
            const float s = fp.G * p.m[j] * inv3;
            ax += s * dx;
            ay += s * dy;
            az += s * dz;
        }
        acc.ax[i] = ax;
        acc.ay[i] = ay;
        acc.az[i] = az;
    }
}
