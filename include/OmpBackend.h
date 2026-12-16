// OmpBackend.h — OpenMP force backend.
// Author: Justin (ECE 4122)
#pragma once
#include "IComputeBackend.h"

class OmpBackend : public IComputeBackend
{
public:
    std::string name() const override { return "omp"; }
    void computeAccelerations(const ParticleSet& p, Accelerations& acc,
                              const ForceParams& fp) override;
};
