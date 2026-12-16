// BackendFactory.cpp — Factory Method with a name -> constructor registry.
// © 2026 Jeff Hurley · Georgia Institute of Technology. All rights reserved.
// Provided solely for students enrolled in ECE 4122/6122. Redistribution prohibited.
#include "BackendFactory.h"

std::map<std::string, BackendFactory::Creator>& BackendFactory::registry()
{
    // Function-local static: constructed on first use, so registration from any
    // translation unit is safe regardless of static-initialization order.
    static std::map<std::string, Creator> s_registry;
    return s_registry;
}

void BackendFactory::registerBackend(const std::string& name, Creator creator)
{
    registry()[name] = std::move(creator);
}

std::unique_ptr<IComputeBackend> BackendFactory::create(const std::string& name)
{
    auto it = registry().find(name);
    if (it == registry().end())
        return nullptr;
    return it->second();
}

std::vector<std::string> BackendFactory::available()
{
    std::vector<std::string> names;
    for (const auto& kv : registry())
        names.push_back(kv.first);
    return names;   // std::map iterates in sorted order
}
