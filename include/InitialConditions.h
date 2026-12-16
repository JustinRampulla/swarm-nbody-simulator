// InitialConditions.h — deterministic rotating-disk initial conditions.
// © 2026 Jeff Hurley · Georgia Institute of Technology. All rights reserved.
// Provided solely for students enrolled in ECE 4122/6122. Redistribution prohibited.
#pragma once
#include <cstdint>
#include "ParticleSet.h"

// Fills 'p' with n particles of equal mass (total mass 1) in a rotating disk of
// radius 1 centered on the origin, using std::mt19937 seeded with 'seed'.
// The draw order is fixed (particle 0 first, each particle's fields in the order
// r, theta, z, noise) so that a given (n, seed) is reproducible on every platform.
void generateRotatingDisk(ParticleSet& p, std::size_t n, std::uint32_t seed, float G);
