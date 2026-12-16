// BackendFactory.h — Factory Method with a name -> constructor registry.
// © 2026 Jeff Hurley · Georgia Institute of Technology. All rights reserved.
// Provided solely for students enrolled in ECE 4122/6122. Redistribution prohibited.
#pragma once
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "IComputeBackend.h"

class BackendFactory
{
public:
    using Creator = std::function<std::unique_ptr<IComputeBackend>()>;

    // Register a backend under a name. Called once per backend at startup.
    static void registerBackend(const std::string& name, Creator creator);

    // Returns nullptr if 'name' is not registered.
    static std::unique_ptr<IComputeBackend> create(const std::string& name);

    // Sorted list of registered names, for --help and error messages.
    static std::vector<std::string> available();

private:
    static std::map<std::string, Creator>& registry();
};
