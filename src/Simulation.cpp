// Simulation.cpp — the Model: leapfrog (kick-drift-kick) integrator.
// © 2026 Jeff Hurley · Georgia Institute of Technology. All rights reserved.
// Provided solely for students enrolled in ECE 4122/6122. Redistribution prohibited.
#include "Simulation.h"
#include "InitialConditions.h"
#include <cmath>
#include <stdexcept>

Simulation::Simulation(const SimulationConfig& cfg, std::unique_ptr<IComputeBackend> backend)
    : m_cfg(cfg), m_backend(std::move(backend))
{
    if (!m_backend)
        throw std::invalid_argument("Simulation requires a non-null backend");
    reset();
}

void Simulation::reset()
{
    generateRotatingDisk(m_p, m_cfg.n, m_cfg.seed, m_cfg.force.G);
    m_a.resize(m_cfg.n);
    m_step = 0;
    m_accValid = false;
}

void Simulation::setBackend(std::unique_ptr<IComputeBackend> backend)
{
    if (!backend)
        throw std::invalid_argument("setBackend requires a non-null backend");
    m_backend = std::move(backend);
    // Accelerations from the previous backend are still numerically valid, so
    // there is no need to recompute them here.
}

void Simulation::step()
{
    const std::size_t n  = m_p.size();
    const float       dt = m_cfg.dt;
    const float       hdt = 0.5f * dt;

    // Kick-drift-kick leapfrog. The first call computes a(t) from scratch; every
    // later call reuses the a(t) left over from the previous step's final kick.
    if (!m_accValid)
    {
        m_backend->computeAccelerations(m_p, m_a, m_cfg.force);
        m_accValid = true;
    }

    // Kick (half step): v(t + dt/2) = v(t) + a(t) * dt/2
    for (std::size_t i = 0; i < n; ++i)
    {
        m_p.vx[i] += hdt * m_a.ax[i];
        m_p.vy[i] += hdt * m_a.ay[i];
        m_p.vz[i] += hdt * m_a.az[i];
    }
    // Drift (full step): r(t + dt) = r(t) + v(t + dt/2) * dt
    for (std::size_t i = 0; i < n; ++i)
    {
        m_p.x[i] += dt * m_p.vx[i];
        m_p.y[i] += dt * m_p.vy[i];
        m_p.z[i] += dt * m_p.vz[i];
    }
    // Force at the new positions — the only O(N^2) work in the step.
    m_backend->computeAccelerations(m_p, m_a, m_cfg.force);
    // Kick (half step): v(t + dt) = v(t + dt/2) + a(t + dt) * dt/2
    for (std::size_t i = 0; i < n; ++i)
    {
        m_p.vx[i] += hdt * m_a.ax[i];
        m_p.vy[i] += hdt * m_a.ay[i];
        m_p.vz[i] += hdt * m_a.az[i];
    }
    ++m_step;
}

Diagnostics Simulation::diagnostics() const
{
    Diagnostics d;
    d.step = m_step;
    const std::size_t n = m_p.size();
    double mtot = 0.0;
    for (std::size_t i = 0; i < n; ++i)
    {
        const double m = m_p.m[i];
        d.kinetic += 0.5 * m * (double(m_p.vx[i]) * m_p.vx[i] +
                                double(m_p.vy[i]) * m_p.vy[i] +
                                double(m_p.vz[i]) * m_p.vz[i]);
        d.comx += m * m_p.x[i];
        d.comy += m * m_p.y[i];
        d.comz += m * m_p.z[i];
        mtot   += m;
        d.checksum += double(m_p.x[i]) + 2.0 * m_p.y[i] + 3.0 * m_p.z[i];
    }
    d.comx /= mtot; d.comy /= mtot; d.comz /= mtot;

    // Softened potential energy, each pair counted once.
    const double G = m_cfg.force.G;
    const double eps2 = m_cfg.force.softening2;
    for (std::size_t i = 0; i < n; ++i)
    {
        for (std::size_t j = i + 1; j < n; ++j)
        {
            const double dx = double(m_p.x[j]) - m_p.x[i];
            const double dy = double(m_p.y[j]) - m_p.y[i];
            const double dz = double(m_p.z[j]) - m_p.z[i];
            d.potential -= G * m_p.m[i] * m_p.m[j] / std::sqrt(dx * dx + dy * dy + dz * dz + eps2);
        }
    }
    return d;
}
