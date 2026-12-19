// ---------------------------------------------------------------------------
// abyss/core/core.cpp — AbyssEngine core implementation
// ---------------------------------------------------------------------------

#include <abyss/core/core.h>

#include <iostream>
#include <cstring>

namespace abyss {

bool Engine::s_initialized = false;
TimePoint Engine::s_startTime = TimePoint();
TimePoint Engine::s_lastFrame = TimePoint();
f64 Engine::s_deltaTime = 0.0;

Result Engine::init() {
    if (s_initialized) return Result::AlreadyInitialized;

    std::cout << ABYSS_VERSION_FULL << " booting...\n";

    s_startTime = std::chrono::high_resolution_clock::now();
    s_lastFrame = s_startTime;
    s_deltaTime = 0.0;

    s_initialized = true;

    std::cout << ABYSS_VERSION_FULL << " initialized.\n";
    return Result::Ok;
}

void Engine::shutdown() {
    if (!s_initialized) return;

    std::cout << ABYSS_VERSION_FULL << " shutting down...\n";

    s_initialized = false;
}

bool Engine::isInitialized() {
    return s_initialized;
}

f64 Engine::time() {
    if (!s_initialized) return 0.0;
    auto now = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<f64>(now - s_startTime).count();
}

f64 Engine::deltaTime() {
    return s_deltaTime;
}

int Engine::runGameMain(int argc, char** argv) {
    (void)argc; (void)argv;
    std::cout << "[ABYSS] Game main entry point.\n";
    return 0;
}

} // namespace abyss