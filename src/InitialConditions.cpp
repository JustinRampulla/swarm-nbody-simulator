// InitialConditions.cpp — deterministic rotating-disk initial conditions.
// © 2026 Jeff Hurley · Georgia Institute of Technology. All rights reserved.
// Provided solely for students enrolled in ECE 4122/6122. Redistribution prohibited.
#include "InitialConditions.h"
#include <cmath>
#include <random>

namespace
{
    // Portable uniform [0, 1): built directly from the 32-bit engine output so the
    // result does not depend on a standard library's uniform_real_distribution,
    // which the C++ standard leaves implementation-defined.
    inline float uniform01(std::mt19937& rng)
    {
        return static_cast<float>(rng() >> 8) * (1.0f / 16777216.0f);
    }
}

void generateRotatingDisk(ParticleSet& p, std::size_t n, std::uint32_t seed, float G)
{
    constexpr float kPi     = 3.14159265358979f;
    constexpr float kRadius = 1.0f;    // disk radius
    constexpr float kThick  = 0.05f;   // half-thickness in z
    constexpr float kNoise  = 0.05f;   // fraction of circular speed added as noise

    p.resize(n);
    const float mass = 1.0f / static_cast<float>(n);   // total mass = 1
    std::mt19937 rng(seed);

    for (std::size_t i = 0; i < n; ++i)
    {
        // sqrt(u) gives a uniform surface density on the disk.
        const float r     = kRadius * std::sqrt(uniform01(rng));
        const float theta = 2.0f * kPi * uniform01(rng);
        const float z     = kThick * (2.0f * uniform01(rng) - 1.0f);
        const float noise = kNoise * (2.0f * uniform01(rng) - 1.0f);

        p.x[i] = r * std::cos(theta);
        p.y[i] = r * std::sin(theta);
        p.z[i] = z;
        p.m[i] = mass;

        // Circular speed for a uniform disk: enclosed mass grows as r^2, so
        // v = sqrt(G * M_enc / r) = sqrt(G * M * r / R^2). Tangential direction.
        const float vc = std::sqrt(G * r / (kRadius * kRadius)) * (1.0f + noise);
        p.vx[i] = -vc * std::sin(theta);
        p.vy[i] =  vc * std::cos(theta);
        p.vz[i] =  0.0f;
    }
}
