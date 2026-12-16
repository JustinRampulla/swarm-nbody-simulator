// IComputeBackend.h — Strategy interface for the O(N^2) force computation.
// © 2026 Jeff Hurley · Georgia Institute of Technology. All rights reserved.
// Provided solely for students enrolled in ECE 4122/6122. Redistribution prohibited.
#pragma once
#include <memory>
#include <string>
#include "ParticleSet.h"

// Physical parameters shared by every backend. Kept in one struct so that a
// backend signature never changes when a parameter is added.
struct ForceParams
{
    float G          = 1.0f;     // gravitational constant (simulation units)
    float softening2 = 0.0025f;  // epsilon^2; softening length epsilon = 0.05
};

// The Strategy pattern: Simulation owns exactly one IComputeBackend and calls
// computeAccelerations() once per step. Serial, OpenMP, CUDA, and MPI backends
// all implement this same interface, so the rest of the program never changes.
class IComputeBackend
{
public:
    virtual ~IComputeBackend() = default;

    // Human-readable name used by --backend=<name> and printed in --test output.
    virtual std::string name() const = 0;

    // Compute a_i = G * sum_{j != i} m_j (r_j - r_i) / (|r_j - r_i|^2 + eps^2)^{3/2}
    // for every particle i. 'acc' is already sized to p.size() on entry.
    // The reference implementation accumulates j in increasing order; a parallel
    // backend is free to reorder as long as it stays within the --verify tolerance.
    virtual void computeAccelerations(const ParticleSet& p,
                                      Accelerations& acc,
                                      const ForceParams& fp) = 0;
};
