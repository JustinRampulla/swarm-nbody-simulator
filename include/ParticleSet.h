// ParticleSet.h — structure-of-arrays particle storage for the Swarm N-body simulation.
// © 2026 Jeff Hurley · Georgia Institute of Technology. All rights reserved.
// Provided solely for students enrolled in ECE 4122/6122. Redistribution prohibited.
#pragma once
#include <cstddef>
#include <vector>

// Structure-of-arrays layout: contiguous x[], y[], z[], ... arrays.
// This layout is deliberate: it vectorizes cleanly under OpenMP and maps
// directly onto coalesced global-memory loads in CUDA. Do not change it to
// an array-of-structs without a good reason written in your report.
struct ParticleSet
{
    std::vector<float> x, y, z;     // positions
    std::vector<float> vx, vy, vz;  // velocities
    std::vector<float> m;           // masses

    void resize(std::size_t n)
    {
        x.assign(n, 0.0f);  y.assign(n, 0.0f);  z.assign(n, 0.0f);
        vx.assign(n, 0.0f); vy.assign(n, 0.0f); vz.assign(n, 0.0f);
        m.assign(n, 0.0f);
    }
    std::size_t size() const { return x.size(); }
};

// Accelerations are kept separate from ParticleSet so a backend can own
// device-side copies of positions without touching the velocities.
struct Accelerations
{
    std::vector<float> ax, ay, az;

    void resize(std::size_t n)
    {
        ax.assign(n, 0.0f); ay.assign(n, 0.0f); az.assign(n, 0.0f);
    }
    std::size_t size() const { return ax.size(); }
};
