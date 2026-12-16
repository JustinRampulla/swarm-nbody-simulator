// Simulation.h — the Model: particle state plus the leapfrog (KDK) integrator.
// © 2026 Jeff Hurley · Georgia Institute of Technology. All rights reserved.
// Provided solely for students enrolled in ECE 4122/6122. Redistribution prohibited.
#pragma once
#include <cstdint>
#include <memory>
#include "IComputeBackend.h"
#include "ParticleSet.h"

struct SimulationConfig
{
    std::size_t   n    = 1024;    // particle count
    std::uint32_t seed = 42;      // std::mt19937 seed for initial conditions
    float         dt   = 0.001f;  // time step (simulation units)
    ForceParams   force;
};

// Diagnostic summary printed by --test and compared by --verify.
struct Diagnostics
{
    std::uint64_t step = 0;
    double kinetic = 0.0, potential = 0.0;      // energies
    double comx = 0.0, comy = 0.0, comz = 0.0;  // center of mass
    double checksum = 0.0;                      // sum over i of (x_i + 2*y_i + 3*z_i)
    double total() const { return kinetic + potential; }
};

class Simulation
{
public:
    Simulation(const SimulationConfig& cfg, std::unique_ptr<IComputeBackend> backend);

    // Regenerate initial conditions from cfg.seed and reset the step counter.
    void reset();

    // Advance one time step with kick-drift-kick leapfrog.
    void step();

    // Replace the force backend at run time (e.g., on a UDP "backend cuda" command).
    void setBackend(std::unique_ptr<IComputeBackend> backend);

    const ParticleSet&       particles() const { return m_p; }
    const Accelerations&     accelerations() const { return m_a; }
    const SimulationConfig&  config() const { return m_cfg; }
    SimulationConfig&        config()       { return m_cfg; }
    const IComputeBackend&   backend() const { return *m_backend; }
    std::uint64_t            stepCount() const { return m_step; }

    // O(N^2) serial energy evaluation — intended for testing, not per-frame use.
    Diagnostics diagnostics() const;

private:
    SimulationConfig                 m_cfg;
    std::unique_ptr<IComputeBackend> m_backend;
    ParticleSet                      m_p;
    Accelerations                    m_a;
    std::uint64_t                    m_step = 0;
    bool                             m_accValid = false;
};
