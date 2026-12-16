// App.cpp — the Controller: polls input, applies commands to the Model, steps
// the Simulation, and asks the View to draw.
// Author: Justin Rampulla (ECE 4122)
#include "App.h"

#include <algorithm>
#include <cstdio>
#include <memory>
#include <random>
#include <stdexcept>

#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#ifdef SWARM_HAVE_OPENMP
#include <omp.h>
#endif

#include "BackendFactory.h"
#include "GlView.h"
#include "OrbitCamera.h"

namespace
{
constexpr float kMinDt = 1e-6f;
constexpr float kMaxDt = 1.0f;  // same upper limit as --dt

// RAII wrapper for glfwInit / glfwTerminate.
class GlfwContext
{
public:
    GlfwContext()
    {
        glfwSetErrorCallback([](int, const char* msg) { std::fprintf(stderr, "GLFW: %s\n", msg); });
        if (!glfwInit()) throw std::runtime_error("could not initialize GLFW");
    }
    ~GlfwContext() { glfwTerminate(); }
    GlfwContext(const GlfwContext&) = delete;
    GlfwContext& operator=(const GlfwContext&) = delete;
};

struct WindowDeleter
{
    void operator()(GLFWwindow* w) const { glfwDestroyWindow(w); }
};
using WindowPtr = std::unique_ptr<GLFWwindow, WindowDeleter>;

WindowPtr createWindow()
{
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    WindowPtr window(glfwCreateWindow(1280, 720, "Swarm", nullptr, nullptr));
    if (!window) throw std::runtime_error("could not create an OpenGL 3.3 core window");
    glfwMakeContextCurrent(window.get());
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
        throw std::runtime_error("could not load OpenGL functions");
    glfwSwapInterval(1);
    return window;
}

// Everything the input callbacks are allowed to change.
class Controller
{
public:
    Controller(Simulation& sim, OrbitCamera& camera) : m_sim(sim), m_camera(camera) {}

    bool paused() const { return m_paused; }

    // Registers this object to receive the window's input events.
    void attach(GLFWwindow* window)
    {
        glfwSetWindowUserPointer(window, this);
        glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int, int action, int) {
            self(w).onKey(w, key, action);
        });
        glfwSetCursorPosCallback(window, [](GLFWwindow* w, double x, double y) {
            self(w).onCursor(w, x, y);
        });
        glfwSetScrollCallback(window, [](GLFWwindow* w, double, double dy) {
            self(w).m_camera.zoom(static_cast<float>(dy));
        });
        glfwGetCursorPos(window, &m_lastX, &m_lastY);
    }

private:
    static Controller& self(GLFWwindow* w)
    {
        return *static_cast<Controller*>(glfwGetWindowUserPointer(w));
    }

    void onCursor(GLFWwindow* window, double x, double y)
    {
        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
        {
            constexpr float kRadiansPerPixel = 0.005f;
            m_camera.rotate(-kRadiansPerPixel * static_cast<float>(x - m_lastX),
                             kRadiansPerPixel * static_cast<float>(y - m_lastY));
        }
        m_lastX = x;
        m_lastY = y;
    }

    void onKey(GLFWwindow* window, int key, int action)
    {
        if (action == GLFW_RELEASE) return;

        // Camera target keys repeat while held.
        constexpr float kPan = 0.03f;
        switch (key)
        {
        case GLFW_KEY_LEFT:      m_camera.pan(-kPan, 0, 0); return;
        case GLFW_KEY_RIGHT:     m_camera.pan( kPan, 0, 0); return;
        case GLFW_KEY_UP:        m_camera.pan(0,  kPan, 0); return;
        case GLFW_KEY_DOWN:      m_camera.pan(0, -kPan, 0); return;
        case GLFW_KEY_PAGE_UP:   m_camera.pan(0, 0,  kPan); return;
        case GLFW_KEY_PAGE_DOWN: m_camera.pan(0, 0, -kPan); return;
        default: break;
        }

        // Simulation commands act once per key press.
        if (action != GLFW_PRESS) return;
        switch (key)
        {
        case GLFW_KEY_ESCAPE:
            glfwSetWindowShouldClose(window, GLFW_TRUE);
            break;
        case GLFW_KEY_SPACE:
            m_paused = !m_paused;
            std::printf("%s\n", m_paused ? "paused" : "resumed");
            break;
        case GLFW_KEY_R:
            m_sim.reset();
            std::printf("reset, seed %u\n", m_sim.config().seed);
            break;
        case GLFW_KEY_N:
            m_sim.config().seed = static_cast<std::uint32_t>(m_random());
            m_sim.reset();
            std::printf("reset, new seed %u\n", m_sim.config().seed);
            break;
        case GLFW_KEY_1: selectBackend("serial"); break;
        case GLFW_KEY_2: selectBackend("omp");    break;
        case GLFW_KEY_LEFT_BRACKET:  setDt(0.5f * m_sim.config().dt); break;
        case GLFW_KEY_RIGHT_BRACKET: setDt(2.0f * m_sim.config().dt); break;
        default: break;
        }
        std::fflush(stdout);
    }

    void selectBackend(const std::string& name)
    {
        auto backend = BackendFactory::create(name);
        if (!backend)
        {
            std::printf("backend %s is not built\n", name.c_str());
            return;
        }
        m_sim.setBackend(std::move(backend));
        std::printf("backend %s\n", name.c_str());
    }

    void setDt(float dt)
    {
        m_sim.config().dt = std::clamp(dt, kMinDt, kMaxDt);
        std::printf("dt %.6g\n", m_sim.config().dt);
    }

    Simulation&        m_sim;
    OrbitCamera&       m_camera;
    std::random_device m_random;
    bool               m_paused = false;
    double             m_lastX = 0.0, m_lastY = 0.0;
};

void updateTitle(GLFWwindow* window, const Simulation& sim, bool paused, double fps)
{
    int threads = 1;
#ifdef SWARM_HAVE_OPENMP
    if (sim.backend().name() == "omp") threads = omp_get_max_threads();
#endif
    char title[256];
    std::snprintf(title, sizeof(title),
                  "Swarm | %.1f fps | %s (%d thread%s) | N=%zu | dt=%.6g | seed=%u | step %llu%s",
                  fps, sim.backend().name().c_str(), threads, threads == 1 ? "" : "s",
                  sim.config().n, sim.config().dt, sim.config().seed,
                  static_cast<unsigned long long>(sim.stepCount()), paused ? " | PAUSED" : "");
    glfwSetWindowTitle(window, title);
}
}  // namespace

int runApp(const SimulationConfig& cfg, const std::string& backendName)
{
    try
    {
        Simulation sim(cfg, BackendFactory::create(backendName));

        // Destruction runs in reverse order: the View releases its GL objects
        // while the window's context still exists, then GLFW shuts down.
        const GlfwContext glfw;
        const WindowPtr window = createWindow();
        GlView view(cfg.n);
        OrbitCamera camera;
        Controller controller(sim, camera);
        controller.attach(window.get());

        double lastTitle = glfwGetTime();
        int frames = 0;
        while (!glfwWindowShouldClose(window.get()))
        {
            glfwPollEvents();
            if (glfwWindowShouldClose(window.get())) break;

            // Update: at most one physics step per frame.
            if (!controller.paused()) sim.step();

            // Render: runs even while paused, so the camera keeps working.
            int width = 0, height = 0;
            glfwGetFramebufferSize(window.get(), &width, &height);
            if (width > 0 && height > 0)
            {
                const float aspect = static_cast<float>(width) / static_cast<float>(height);
                view.draw(sim.particles(), camera.viewProjection(aspect), width, height);
            }
            glfwSwapBuffers(window.get());

            ++frames;
            const double now = glfwGetTime();
            if (now - lastTitle >= 0.5)
            {
                updateTitle(window.get(), sim, controller.paused(), frames / (now - lastTitle));
                lastTitle = now;
                frames = 0;
            }
        }
        return 0;
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }
}
