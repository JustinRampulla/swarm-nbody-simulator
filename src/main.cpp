// main.cpp — Swarm N-body: command-line front end (headless modes and the
// windowed OpenGL view).
// © 2026 Jeff Hurley · Georgia Institute of Technology. All rights reserved.
// Provided solely for students enrolled in ECE 4122/6122. Redistribution prohibited.
//
// Usage:
//   swarm --test   [--backend=NAME] [--n=N] [--seed=S] [--steps=K] [--dt=DT]
//   swarm --bench  [--backend=NAME] [--n=N] [--seed=S] [--steps=K] [--dt=DT]
//   swarm --verify=NAME_A,NAME_B    [--n=N] [--seed=S] [--steps=K] [--dt=DT]
//   swarm          [--backend=NAME] [--n=N] [--seed=S] [--dt=DT] [--port=P]   (windowed)
//
// Every mode prints "Invalid input." to stdout and returns 1 on a malformed or
// unknown option, an unregistered backend, or an out-of-range value.

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "BackendFactory.h"
#include "SerialBackend.h"
#include "Simulation.h"
#ifdef SWARM_HAVE_OPENMP
#include "OmpBackend.h"
#endif
#ifdef SWARM_HAVE_GL
#include "App.h"
#endif


// ---------------------------------------------------------------------------
// Backend registration. Add your OpenMP / CUDA backends here.
// ---------------------------------------------------------------------------
static void registerBackends()
{
    BackendFactory::registerBackend("serial", [] { return std::make_unique<SerialBackend>(); });
#ifdef SWARM_HAVE_OPENMP
    BackendFactory::registerBackend("omp", [] { return std::make_unique<OmpBackend>(); });
#endif
}

// ---------------------------------------------------------------------------
// Minimal option parsing: --key or --key=value. Anything else is invalid.
// ---------------------------------------------------------------------------
struct Options
{
    std::string mode = "window";       // window | test | bench | verify
    std::string backend = "serial";
    std::string verifyA, verifyB;
    SimulationConfig cfg;
    std::uint64_t steps = 100;
    unsigned short port = 61220;
};

[[noreturn]] static void invalid()
{
    std::cout << "Invalid input." << std::endl;
    std::exit(1);
}

static bool parseUnsigned(const std::string& s, unsigned long long& out)
{
    if (s.empty()) return false;
    for (char c : s) if (c < '0' || c > '9') return false;
    errno = 0;
    out = std::strtoull(s.c_str(), nullptr, 10);
    return errno != ERANGE;  // reject values too large to represent
}

static bool parseFloat(const std::string& s, float& out)
{
    if (s.empty()) return false;
    char* end = nullptr;
    const double v = std::strtod(s.c_str(), &end);
    if (*end != '\0' || !std::isfinite(v)) return false;
    out = static_cast<float>(v);
    return true;
}

static Options parseArgs(int argc, char* argv[])
{
    Options o;
    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg.rfind("--", 0) != 0) invalid();
        std::string key = arg.substr(2), val;
        const auto eq = key.find('=');
        if (eq != std::string::npos) { val = key.substr(eq + 1); key = key.substr(0, eq); }

        unsigned long long u = 0; float f = 0.0f;
        if      (key == "test"  && eq == std::string::npos) o.mode = "test";
        else if (key == "bench" && eq == std::string::npos) o.mode = "bench";
        else if (key == "verify")
        {
            const auto comma = val.find(',');
            if (comma == std::string::npos) invalid();
            o.mode = "verify";
            o.verifyA = val.substr(0, comma);
            o.verifyB = val.substr(comma + 1);
            if (o.verifyA.empty() || o.verifyB.empty()) invalid();
        }
        else if (key == "backend" && !val.empty()) o.backend = val;
        else if (key == "n"     && parseUnsigned(val, u) && u >= 2 && u <= 1000000) o.cfg.n = u;
        else if (key == "seed"  && parseUnsigned(val, u) && u <= 0xFFFFFFFFull)      o.cfg.seed = static_cast<std::uint32_t>(u);
        else if (key == "steps" && parseUnsigned(val, u) && u >= 1)                  o.steps = u;
        else if (key == "port"  && parseUnsigned(val, u) && u >= 1024 && u <= 65535) o.port = static_cast<unsigned short>(u);
        else if (key == "dt"    && parseFloat(val, f) && f > 0.0f && f <= 1.0f)      o.cfg.dt = f;
        else invalid();
    }
    return o;
}

static std::unique_ptr<IComputeBackend> makeBackendOrDie(const std::string& name)
{
    auto b = BackendFactory::create(name);
    if (!b) invalid();
    return b;
}

// ---------------------------------------------------------------------------
// Headless modes.
// ---------------------------------------------------------------------------
static void printDiagnostics(const Simulation& sim)
{
    const Diagnostics d = sim.diagnostics();
    std::printf("backend   %s\n", sim.backend().name().c_str());
    std::printf("n         %zu\n", sim.config().n);
    std::printf("seed      %u\n", sim.config().seed);
    std::printf("dt        %.6g\n", sim.config().dt);
    std::printf("step      %llu\n", static_cast<unsigned long long>(d.step));
    std::printf("kinetic   %.6f\n", d.kinetic);
    std::printf("potential %.6f\n", d.potential);
    std::printf("total     %.6f\n", d.total());
    std::printf("com       %.6f %.6f %.6f\n", d.comx, d.comy, d.comz);
    std::printf("checksum  %.4f\n", d.checksum);
}

static int runTest(const Options& o)
{
    Simulation sim(o.cfg, makeBackendOrDie(o.backend));
    for (std::uint64_t k = 0; k < o.steps; ++k) sim.step();
    printDiagnostics(sim);
    return 0;
}

static int runBench(const Options& o)
{
    Simulation sim(o.cfg, makeBackendOrDie(o.backend));
    sim.step();  // warm-up: first-step allocation, thread pool start, device init
    const auto t0 = std::chrono::steady_clock::now();
    for (std::uint64_t k = 0; k < o.steps; ++k) sim.step();
    const auto t1 = std::chrono::steady_clock::now();
    const double sec = std::chrono::duration<double>(t1 - t0).count();
    const double stepsPerSec = static_cast<double>(o.steps) / sec;
    // One force evaluation per step, N^2 interactions, ~20 flops each.
    const double gflops = 20.0 * double(o.cfg.n) * double(o.cfg.n) * stepsPerSec / 1e9;
    std::printf("backend %s n %zu steps %llu time %.4f s steps/s %.2f ms/step %.3f GFLOP/s %.2f\n",
                sim.backend().name().c_str(), o.cfg.n,
                static_cast<unsigned long long>(o.steps), sec, stepsPerSec,
                1000.0 / stepsPerSec, gflops);
    return 0;
}

static int runVerify(const Options& o)
{
    Simulation a(o.cfg, makeBackendOrDie(o.verifyA));
    Simulation b(o.cfg, makeBackendOrDie(o.verifyB));
    for (std::uint64_t k = 0; k < o.steps; ++k) { a.step(); b.step(); }

    const ParticleSet& pa = a.particles();
    const ParticleSet& pb = b.particles();
    double maxPos = 0.0, maxVel = 0.0;
    for (std::size_t i = 0; i < pa.size(); ++i)
    {
        maxPos = std::max({maxPos, std::fabs(double(pa.x[i]) - pb.x[i]),
                                   std::fabs(double(pa.y[i]) - pb.y[i]),
                                   std::fabs(double(pa.z[i]) - pb.z[i])});
        maxVel = std::max({maxVel, std::fabs(double(pa.vx[i]) - pb.vx[i]),
                                   std::fabs(double(pa.vy[i]) - pb.vy[i]),
                                   std::fabs(double(pa.vz[i]) - pb.vz[i])});
    }
    const Diagnostics da = a.diagnostics(), db = b.diagnostics();
    const double dE = std::fabs(da.total() - db.total());

    // Tolerances used for grading. Reordered float summation across N=1024..16384
    // particles and 100 steps stays well inside these; a real bug does not.
    const double kPosTol = 1e-3, kVelTol = 1e-2, kEnergyTol = 1e-4;
    const bool pass = maxPos < kPosTol && maxVel < kVelTol && dE < kEnergyTol;

    std::printf("verify %s vs %s  n %zu  steps %llu\n", o.verifyA.c_str(), o.verifyB.c_str(),
                o.cfg.n, static_cast<unsigned long long>(o.steps));
    std::printf("max |dpos| %.3e (tol %.0e)\n", maxPos, kPosTol);
    std::printf("max |dvel| %.3e (tol %.0e)\n", maxVel, kVelTol);
    std::printf("|dE|       %.3e (tol %.0e)\n", dE, kEnergyTol);
    std::printf("%s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 2;
}

// ---------------------------------------------------------------------------
// Windowed mode (OpenGL view + keyboard/mouse controller).
// ---------------------------------------------------------------------------
static int runWindow(const Options& o)
{
    // TODO: construct Simulation, open the OpenGL window, and run the controller
    // loop (poll input -> apply commands -> step -> upload -> draw). Until then:
    makeBackendOrDie(o.backend);  // reject a bad --backend before opening a window
#ifdef SWARM_HAVE_GL
    return runApp(o.cfg, o.backend);
#else
    std::cout << "Windowed mode was not built. Reconfigure with -DSWARM_WITH_GL=ON." << std::endl;
    return 1;
#endif
}

int main(int argc, char* argv[])
{
    registerBackends();
    const Options o = parseArgs(argc, argv);
    if (o.mode == "test")   return runTest(o);
    if (o.mode == "bench")  return runBench(o);
    if (o.mode == "verify") return runVerify(o);
    return runWindow(o);
}