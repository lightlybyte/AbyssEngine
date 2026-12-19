// ---------------------------------------------------------------------------
// abyss/main.cpp — AbyssEngine entry point (2026.12)
// ---------------------------------------------------------------------------

#include <abyss/core/core.h>
#include <abyss/memory/memory.h>
#include <abyss/physics/physics.h>
#include <abyss/render/renderer.h>
#include <abyss/anticheat/anticheat.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <iostream>
#include <chrono>

using namespace abyss;

int main() {
    // Initialize engine core
    if (Engine::init() != Result::Ok) {
        std::cerr << "[ABYSS] Failed to initialize engine core.\n";
        return 1;
    }

    // Initialize anticheat
    anticheat::gAnticheat().init();

    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "[ABYSS] Failed to initialize GLFW.\n";
        return 1;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    const u32 kWidth = 1280;
    const u32 kHeight = 720;

    GLFWwindow* window = glfwCreateWindow((int)kWidth, (int)kHeight,
                                          "AbyssEngine 2026.12", nullptr, nullptr);
    if (!window) {
        std::cerr << "[ABYSS] Failed to create window.\n";
        glfwTerminate();
        return 1;
    }

    // Initialize renderer
    render::Renderer renderer;
    if (!renderer.init(window, kWidth, kHeight)) {
        std::cerr << "[ABYSS] Failed to initialize renderer.\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // Initialize physics world
    physics::World physicsWorld;

    // Create a ground plane
    physics::Body ground{};
    ground.id = 0;
    ground.position = {0, -1, 0};
    ground.shape.type = physics::ShapeType::Plane;
    ground.shape.planeNormal = {0, 1, 0};
    ground.shape.planeOffset = 0.0f;
    ground.mass = 0.0f; // static
    ground.invMass = 0.0f;
    ground.kinematic = true;
    u32 groundId = physicsWorld.addBody(ground);

    // Create a falling sphere
    physics::Body sphere{};
    sphere.position = {0, 10, 0};
    sphere.shape.type = physics::ShapeType::Sphere;
    sphere.shape.radius = 0.5f;
    sphere.mass = 1.0f;
    u32 sphereId = physicsWorld.addBody(sphere);

    // Camera
    render::Camera camera{};
    camera.position = {0, 5, -10};
    camera.forward = {0, -0.5f, 1};
    camera.up = {0, 1, 0};
    camera.aspect = (f32)kWidth / (f32)kHeight;

    double lastTime = glfwGetTime();
    u32 frameCount = 0;

    std::cout << "[ABYSS] Engine running. Close window to exit.\n";

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        double now = glfwGetTime();
        f32 dt = (f32)(now - lastTime);
        lastTime = now;

        // Anticheat: validate input delta
        if (!anticheat::gAnticheat().validateInputDelta(dt)) {
            std::cerr << "[ABYSS] Anticheat violation: invalid delta time.\n";
        }

        // Anticheat frame
        anticheat::gAnticheat().frame();

        // Step physics
        physicsWorld.step(dt);

        // Begin frame
        renderer.beginFrame(camera);

        // End frame (culling)
        renderer.endFrame();

        // Present
        renderer.present();

        // Frame memory reset (frame arena)
        memory::frameContext().endFrame();

        frameCount++;
        if (frameCount % 60 == 0) {
            std::cout << "[ABYSS] Frame " << frameCount
                      << " | Drawn: " << renderer.drawnCount()
                      << " | Culled: " << renderer.culledCount()
                      << " | Physics bodies: " << physicsWorld.bodyCount() << "\n";
        }
    }

    // Shutdown
    renderer.shutdown();
    anticheat::gAnticheat().shutdown();
    glfwDestroyWindow(window);
    glfwTerminate();
    Engine::shutdown();

    std::cout << "[ABYSS] Shutdown complete.\n";
    return 0;
}