# Physics System

AbyssEngine's physics system is a rigid body dynamics engine with spatial hash broadphase, narrow phase collision detection, constraint solving, and speculative continuous collision detection (CCD).

## World

The `World` class manages all bodies, contacts, and the simulation step:

```cpp
WorldConfig config;
config.gravity = {0, -9.81f, 0};
config.fixedDt = 1.0f / 60.0f;
config.solverIterations = 10;
config.enableCCD = true;

World world(config);

u32 bodyId = world.addBody(body);
world.step(dt);
```

## Body

Each `Body` represents a rigid body with transform, velocity, mass, and shape:

```cpp
struct Body {
    u32 id = UINT32_MAX;
    bool active = true;
    bool kinematic = false;  // Unaffected by forces, affects others
    bool asleep = false;     // Excluded from simulation when sleeping

    Vec3 position = {0, 0, 0};
    Quat rotation = {0, 0, 0, 1};
    Vec3 linearVelocity = {0, 0, 0};
    Vec3 angularVelocity = {0, 0, 0};

    f32 mass = 1.0f;
    f32 invMass = 1.0f;
    Mat3 invInertia = Mat3(1.0f);

    f32 friction = 0.6f;
    f32 restitution = 0.2f;
    Shape shape;
};
```

**Body types:**
- **Dynamic** (`mass > 0`, `kinematic = false`) — Fully simulated
- **Kinematic** (`mass = 0`, `kinematic = true`) — Moves by velocity, not forces; participates in collisions
- **Static** (`mass = 0`, `kinematic = false`) — Immobile, participates in collisions

## Shapes

| Shape | Parameters | Use Case |
|-------|-----------|----------|
| Sphere | `radius` | Balls, simple approximations |
| Box | `halfExtents` | Crates, platforms, characters |
| Plane | `planeNormal`, `planeOffset` | Ground, walls |
| Capsule | `radius`, `capsuleHalfLength` | Characters, pillars |

## Simulation Step

Each `step(dt)` performs sub-stepping for stability:

1. **Integrate** — Apply gravity, forces, damping; update position/rotation
2. **Broad Phase** — Spatial hash to find candidate colliding pairs
3. **Narrow Phase** — Exact collision detection for candidate pairs
4. **CCD** — Continuous collision detection for fast-moving bodies (if enabled)
5. **Resolve Contacts** — Impulse-based constraint solving with friction
6. **Update Sleeping** — Put low-energy bodies to sleep

```cpp
f32 remaining = dt;
while (remaining > 1e-4f && subSteps < maxSubSteps) {
    f32 h = min(remaining, fixedDt);
    integrate(h);
    broadPhase();
    narrowPhase();
    if (enableCCD) speculativeCCD(h);
    resolveContacts(h, solverIterations);
    updateSleeping(h);
    remaining -= h;
}
```

## Broad Phase

A uniform spatial hash grid partitions bodies by AABB. Each body is assigned to **all grid cells its AABB overlaps** (multi-cell support).

**Fixes applied:**
- ✅ Kinematic bodies included in broadphase (previously excluded)
- ✅ Multi-cell AABB assignment — body assigned to every overlapping cell
- ✅ Grid bounds clamping prevents out-of-range indices
- ✅ Duplicate pairs eliminated via sort + unique

## Narrow Phase

Exact collision tests for each candidate pair:

| Pair | Test | Status |
|------|------|--------|
| Sphere-Sphere | Distance check | ✅ Implemented |
| Sphere-Plane | Point-plane distance | ✅ Implemented |
| Box-Box | Separating Axis Theorem (SAT) | ✅ Implemented |
| Box-Sphere | Closest point on box to sphere center | ✅ Implemented |
| Box-Plane | AABB-plane overlap | ✅ Implemented |
| Sphere-Sphere (fallback) | Default for unsupported pairs | ✅ Implemented |

**Contact manifold:**
- `normal` — Collision normal (from A to B)
- `point` — Contact point in world space
- `depth` — Penetration depth
- `friction` — Combined friction coefficient
- `restitution` — Combined bounciness

## Constraint Solving

Impulse-based solver with:
- **Normal impulse** — Resolves penetration and restitution
- **Friction impulse** — Coulomb friction with static/dynamic approximation
- **Baumgarte stabilization** — Position correction to prevent drift
- **Warm starting** — Not yet implemented (planned)
- **Solver iterations** — Configurable (default: 10)

## Sleeping

Bodies with kinetic energy below `sleepThreshold` for `sleepTime` seconds are put to sleep. Sleeping bodies are excluded from integration and collision resolution until awakened by a collision or external force.

## Continuous Collision Detection (CCD)

`speculativeCCD()` provides speculative CCD infrastructure. Currently implements:
- Displacement-based threshold check (`ccdThreshold`)
- Conservative advancement placeholder (to be implemented)

**Pending:** Proper conservative advancement — cast ray along displacement, find earliest impact, advance to that point, repeat.

## Raycast

`raycast(origin, direction, maxDist)` returns the first body hit along a ray:

```cpp
auto hit = world.raycast({0, 10, 0}, {0, -1, 0}, 100.0f);
if (hit) {
    auto [bodyId, hitPoint] = *hit;
    // bodyId is the hit body, hitPoint is the intersection point
}
```

Supports sphere, plane, and box (sphere approximation) shapes.

## Configuration

| Setting | Default | Description |
|---------|---------|-------------|
| `gravity` | `{0, -9.81f, 0}` | World gravity vector |
| `fixedDt` | `1/60` | Fixed substep size |
| `maxSubSteps` | `8` | Maximum substeps per frame |
| `solverIterations` | `10` | Constraint solver iterations |
| `slop` | `0.005` | Penetration slop tolerance |
| `baumgarte` | `0.2` | Position correction factor |
| `sleepThreshold` | `0.01` | Sleep energy threshold |
| `sleepTime` | `0.5` | Seconds before sleeping |
| `enableCCD` | `true` | Enable continuous collision detection |
| `ccdThreshold` | `0.1` | CCD velocity threshold |

## Known Limitations

- No warm starting (solver starts from zero each iteration)
- No stacked body stabilization beyond Baumgarte
- CCD is placeholder — conservative advancement not yet implemented
- No broadphase for dynamic grid resizing (fixed 4096 cells)
- Box-box manifold uses simplified normal/depth (not full contact manifold with multiple points)
