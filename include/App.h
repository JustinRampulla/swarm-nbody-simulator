// App.h — the Controller: input handling and the main loop.
// Author: Justin (ECE 4122)
#pragma once
#include <string>
#include "Simulation.h"

// Opens the window and runs until Esc or the window is closed.
// 'backendName' must be registered. Returns the process exit status.
int runApp(const SimulationConfig& cfg, const std::string& backendName);
