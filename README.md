# Swarm — ECE 4122 Final Project
## Parallel N-Body Gravity Simulator

**Author:** Justin Rampulla  
**Course:** ECE 4122 — Georgia Institute of Technology  
**Starter code:** © 2026 Jeff Hurley · Georgia Institute of Technology. All rights reserved.  
Provided solely for students enrolled in ECE 4122/6122. Redistribution prohibited.

**Demonstration video:** (https://youtu.be/AISnS9NkJbA)

---

## Overview

Swarm is an N-body gravity simulator with serial and OpenMP compute backends and an interactive OpenGL visualization. The simulation advances particle positions and velocities while the graphical application renders the particle system and provides interactive camera and simulation controls.

The application supports switching between the serial and OpenMP backends while running. The graphical interface also supports pausing, resetting, changing the random seed, adjusting the timestep, and moving the camera.

## Build environment

**Test environment:** Georgia Tech PACE Linux cluster  
**Compiler:** GCC 12.3.0  
**CMake:** 3.31.8  
**CPU allocation:** 8 CPUs  
**GPU allocation:** NVIDIA H100 (Slurm allocation)

The exact CPU model and measured window frame rate were not recorded and are intentionally left unspecified.

## Build

### Requirements

- CMake 3.18 or newer
- C and C++ compilers with C++17 support
- OpenMP support for the parallel backend
- OpenGL
- GLFW
- GLM
- GLAD (included in `third_party/glad`)

### PACE build

The following configuration was successfully used on the PACE Linux cluster. Dependency fetching was enabled because GLFW and GLM were not installed system-wide.

```bash
cmake -S . -B build-gl \
  -DCMAKE_BUILD_TYPE=Release \
  -DSWARM_WITH_GL=ON \
  -DSWARM_WITH_OPENMP=ON \
  -DSWARM_FETCH_DEPS=ON

cmake --build build-gl --config Release --parallel
```

The build completed successfully, including `App.cpp`, `GlView.cpp`, `OmpBackend.cpp`, and the GLAD source.

### Run the graphical application

From a graphical desktop session:

```bash
./build-gl/swarm
```

On PACE, launch the graphical application from a terminal inside an Open OnDemand interactive desktop session.

## Command-line testing

Run the serial backend:

```bash
./build-gl/swarm --test --backend=serial --n=1024 --steps=100
```

Run the OpenMP backend:

```bash
./build-gl/swarm --test --backend=omp --n=1024 --steps=100
```

Compare serial and OpenMP results:

```bash
./build-gl/swarm --verify=serial,omp --n=1024 --steps=100
```

A larger OpenMP stress test was also completed:

```bash
./build-gl/swarm --test --backend=omp --n=8192 --steps=1000
```

The 8,192-particle, 1,000-step run completed and produced finite energy, center-of-mass, and checksum diagnostics.

## Performance

Performance measurements were collected on a single PACE allocation with 8 CPUs. Each thread-count configuration was run three times for **8,192 particles over 100 steps**. The table reports the median runtime of the three runs.

| OpenMP threads | Median runtime (s) | Speedup vs. 1 thread | Parallel efficiency |
|---:|---:|---:|---:|
| 1 | 23.1127 | 1.00× | 100.0% |
| 2 | 11.5917 | 1.99× | 99.7% |
| 4 | 5.7916 | 3.99× | 99.8% |
| 8 | 2.9496 | 7.84× | 97.9% |

**Speedup** is calculated as the one-thread median runtime divided by the median runtime at the given thread count. **Parallel efficiency** is speedup divided by the thread count.

With eight threads, the measured runtime was approximately 87.2% lower than with one OpenMP thread. The results show near-linear scaling across the tested thread counts on this allocation.

### Benchmark reproduction

```bash
for threads in 1 2 4 8; do
  echo "===== OMP_NUM_THREADS=$threads ====="
  for run in 1 2 3; do
    OMP_NUM_THREADS=$threads OMP_DYNAMIC=FALSE \
      ./build-gl/swarm --bench --backend=omp --n=8192 --steps=100
  done
done
```

Use the benchmark timing reported by the program to calculate the medians. These measurements are specific to the PACE allocation and may vary with system load and hardware.

## Controls

| Input | Action |
|---|---|
| Left mouse drag | Rotate/orbit the camera |
| Mouse wheel / scroll | Zoom |
| Arrow keys | Pan the camera |
| PageUp / PageDown | Move the camera vertically |
| Space | Pause or resume the simulation |
| R | Reset the simulation |
| N | Generate a new random seed |
| 1 | Switch to the serial backend |
| 2 | Switch to the OpenMP backend |
| `[` | Decrease the timestep |
| `]` | Increase the timestep |
| Esc | Exit the application |

All listed interactive controls were tested successfully in the PACE graphical desktop session.

## Design

The project separates simulation, compute backends, and visualization:

- **Simulation:** Owns and advances the simulation state.
- **IComputeBackend:** Defines the compute-backend interface.
- **SerialBackend:** Provides the serial implementation.
- **OmpBackend:** Provides the OpenMP-parallel implementation.
- **GlView:** Handles OpenGL particle visualization.
- **OrbitCamera:** Implements interactive camera movement.
- **App.cpp:** Connects the simulation, rendering, input handling, and application loop.

The renderer updates the particle buffer once per frame using `glBufferSubData`. The application continues rendering while the simulation is paused, allowing the camera to remain interactive.

## Validation summary

The following checks were completed successfully on PACE:

- Release build with OpenGL and OpenMP enabled.
- Serial command-line simulation test.
- OpenMP command-line simulation test.
- Serial/OpenMP verification at 1,024 particles and 100 steps; reported position, velocity, and energy differences were all zero at the displayed precision.
- Graphical application launch and particle rendering.
- Pause/resume, reset, backend switching, and camera rotation controls.
- OpenMP stress test with 8,192 particles over 1,000 steps.

## Notes

- The CUDA option is not documented as a supported backend here; the validated compute backends are serial and OpenMP.
- Add the final demonstration video URL before submission.
- Confirm any course-specific submission requirements and attribution language before publishing or redistributing this file.
