#pragma once
// ---------------------------------------------------------------------------
// abyss/physics/physics.h — High-performance rigid body physics
// ---------------------------------------------------------------------------

#include <abyss/core/core.h>

#include <vector>
#include <cstdint>
#include <optional>

namespace abyss::physics {

// ---------------------------------------------------------------------------
// Shapes
// ---------------------------------------------------------------------------

enum class ShapeType : u8 {
    Sphere = 0,
    Box = 1,
    Plane = 2,
    Capsule = 3,
    None = 4,
};

struct Shape {
    ShapeType type = ShapeType::None;
    f32 radius = 0.5f;
    Vec3 halfExtents = {0.5f, 0.5f, 0.5f};
    Vec3 planeNormal = {0, 1, 0};
    f32 planeOffset = 0.0f;
    f32 capsuleHalfLength = 0.5f;
};

// ---------------------------------------------------------------------------
// Body
// ---------------------------------------------------------------------------

struct Body {
    u32 id = UINT32_MAX;
    bool active = true;
    bool kinematic = false;
    bool asleep = false;

    Vec3 position = {0, 0, 0};
    Quat rotation = {0, 0, 0, 1};
    Vec3 linearVelocity = {0, 0, 0};
    Vec3 angularVelocity = {0, 0, 0};
    Vec3 forceAccum = {0, 0, 0};
    Vec3 torqueAccum = {0, 0, 0};

    f32 mass = 1.0f;
    f32 invMass = 1.0f;
    Mat3 invInertia = Mat3(1.0f);

    f32 linearDamping = 0.99f;
    f32 angularDamping = 0.99f;
    f32 friction = 0.6f;
    f32 restitution = 0.2f;

    Shape shape;

    f32 sleepEnergy = 0.0f;
    f32 sleepTimer = 0.0f;

    Mat4 transform = Mat4(1.0f);
};

// ---------------------------------------------------------------------------
// Contact
// ---------------------------------------------------------------------------

struct Contact {
    u32 bodyA = UINT32_MAX;
    u32 bodyB = UINT32_MAX;
    Vec3 normal = {0, 0, 0};
    Vec3 point = {0, 0, 0};
    f32 depth = 0.0f;
    f32 friction = 0.6f;
    f32 restitution = 0.2f;
};

// ---------------------------------------------------------------------------
// World configuration
// ---------------------------------------------------------------------------

struct WorldConfig {
    Vec3 gravity = {0, -9.81f, 0};
    f32 fixedDt = 1.0f / 60.0f;
    i32 maxSubSteps = 8;
    i32 solverIterations = 10;
    f32 slop = 0.005f;
    f32 baumgarte = 0.2f;
    f32 sleepThreshold = 0.01f;
    f32 sleepTime = 0.5f;
    bool enableCCD = true;
    f32 ccdThreshold = 0.1f;
};

// ---------------------------------------------------------------------------
// World
// ---------------------------------------------------------------------------

class World {
public:
    explicit World(const WorldConfig& config = WorldConfig{});
    ~World();

    World(const World&) = delete;
    World& operator=(const World&) = delete;

    // Body management
    u32 addBody(const Body& body);
    void removeBody(u32 id);
    Body* getBody(u32 id);
    const Body* getBody(u32 id) const;
    u32 bodyCount() const;

    // Configuration
    void setGravity(const Vec3& g);
    const WorldConfig& config() const { return m_config; }

    // Step the simulation
    void step(f32 dt);

    // Raycast — returns first hit body id and hit point
    std::optional<std::pair<u32, Vec3>> raycast(
        const Vec3& origin, const Vec3& direction, f32 maxDist) const;

    // Access contacts (read-only after step)
    const std::vector<Contact>& contacts() const { return m_contacts; }

private:
    void integrate(f32 dt);
    void broadPhase();
    void narrowPhase();
    void resolveContacts(f32 dt, i32 iterations);
    void updateSleeping(f32 dt);
    void speculativeCCD(f32 dt);

    WorldConfig m_config;

    std::vector<Body> m_bodies;
    std::vector<Contact> m_contacts;

    // Spatial hash for broad phase
    struct Cell {
        std::vector<u32> bodies;
    };
    std::vector<Cell> m_grid;
    f32 m_cellSize = 4.0f;

    u32 m_nextId = 0;
};

} // namespace abyss::physics