// SerialBackend.h — reference single-threaded force computation.
// © 2026 Jeff Hurley · Georgia Institute of Technology. All rights reserved.
// Provided solely for students enrolled in ECE 4122/6122. Redistribution prohibited.
#pragma once
#include "IComputeBackend.h"

class SerialBackend : public IComputeBackend
{
public:
    std::string name() const override { return "serial"; }
    void computeAccelerations(const ParticleSet& p, Accelerations& acc,
                              const ForceParams& fp) override;
};
