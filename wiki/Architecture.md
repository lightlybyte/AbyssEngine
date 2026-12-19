# Architecture

AbyssEngine follows a modular, layered architecture where each subsystem is independently testable and replaceable. The core library is designed to compile standalone — windowing and rendering are optional features gated behind CMake options.

## Module Overview

```
┌─────────────────────────────────────────────────────────┐
│                   AbyssEngine v2026.12                   │
├─────────────┬─────────────┬─────────────┬───────────────┤
│   Core      │   Memory    │   Physics   │   Renderer    │
│   (core)    │   (memory)  │   (physics) │   (render)    │
├─────────────┴─────────────┴─────────────┴───────────────┤
│                   Anticheat (anticheat)                 │
├─────────────────────────────────────────────────────────┤
│                  Ferrite Transpiler (ferrite/)          │
├─────────────────────────────────────────────────────────┤
│               GLFW / Vulkan (optional)                  │
└─────────────────────────────────────────────────────────┘
```

### Core (`include/abyss/core/`)

Engine lifecycle management, type aliases, math types (via GLM), versioning, and subsystem registration.

**Key components:**
- `Engine` — Singleton managing subsystem initialization and shutdown
- `Version` — `yyyy.mm` version string (2026.12)
- `Result` — Error/result type for fail-safe operations

### Memory (`include/abyss/memory/`)

Tiered memory system with three allocators and a debug tracker.

**Allocators:**
| Allocator | Use Case | Semantics |
|-----------|----------|-----------|
| `Arena` | Frame-scoped allocations | Bump-pointer, reset per frame |
| `Pool` | Fixed-size object pools | Free-list, O(1) alloc/dealloc |
| `StackAllocator` | Temporary scratch space | Stack-based, marker restore |

**Tracker (debug only):** Records all allocations with file/line/function for leak detection. Records are erased on deallocation — no stale tracking.

### Physics (`include/abyss/physics/`)

Rigid body dynamics with spatial hash broadphase, narrow phase collision detection, and constraint solving.

**Features:**
- Body types: dynamic, kinematic, static
- Shapes: sphere, box, plane, capsule
- Broadphase: uniform spatial grid with multi-cell AABB assignment
- Narrow phase: sphere-sphere, sphere-plane, box-box, box-sphere, box-plane
- CCD: speculative continuous collision detection (placeholder, infrastructure ready)
- Sleeping: energy-based sleep for inactive bodies
- Raycast: sphere/plane/box intersection queries

### Renderer (`include/abyss/render/`)

Vulkan 1.3 rendering pipeline with GPU resource management.

**Foundation (implemented):**
- Vulkan instance, device, physical device selection
- Swapchain creation and presentation
- Render pass, framebuffers, command pools
- Semaphore and fence synchronization
- Frustum culling (sphere/AABB)
- Shadow map declarations (directional/point/spot)

**Pending implementation:** depth attachment, depth testing, draw call recording, mesh/texture upload pipelines, descriptor management, swapchain recreation on resize.

### Anticheat (`include/abyss/anticheat/`)

Integrity and anti-tamper utilities for multiplayer and distributed scenarios.

## Subsystem Lifecycle

Each subsystem follows explicit initialization and shutdown:

```cpp
// 1. Initialize subsystems
engine.initMemory();
engine.initPhysics();
engine.initRenderer();

// 2. Game loop
while (engine.isRunning()) {
    f32 dt = engine.frameTime();
    engine.processInput();
    engine.physics->step(dt);
    engine.renderer->beginFrame();
    engine.renderer->endFrame();
}

// 3. Shutdown (reverse order)
engine.shutdownRenderer();
engine.shutdownPhysics();
engine.shutdownMemory();
```

## Data Flow

```
Input → Game Logic → Physics Step → Culling → Render → Present
   ↑                                                        │
   └──────────────────── Frame Boundary ────────────────────┘
```

1. **Input** — GLFW events polled, translated to engine input actions
2. **Game Logic** — Entity/component updates, script execution (Ferrite)
3. **Physics Step** — Integration, broadphase, narrow phase, constraint solving, CCD
4. **Culling** — Frustum culling removes non-visible render objects
5. **Render** — Command buffer recording, draw calls, swapchain present
6. **Present** — Frame presented to window, sync objects signaled

## Build Configuration

AbyssEngine uses modern CMake with portable dependency discovery:

```cmake
# Core library (always built)
add_library(abyss_core STATIC ...)

# Optional windowing/rendering
if(ABYSS_ENABLE_WINDOWING)
    find_package(GLFW3 REQUIRED)
    find_package(Vulkan REQUIRED)
    target_link_libraries(abyss_core PRIVATE glfw Vulkan::Vulkan)
endif()
```

See [Build System](Build-System.md) for detailed CMake configuration.

## Cross-Platform Notes

| Platform | Compiler | Status |
|----------|----------|--------|
| Windows 10/11 | MSVC 19.30+, MinGW-w64 | ✅ Tested |
| Linux (x86_64) | GCC 11+, Clang 13+ | ✅ Tested |
| macOS | Clang 13+ | ⚠️ Untested |

## Future Architecture

Planned additions (not yet implemented):
- **Entity Component System (ECS)** — Data-oriented game object model
- **Resource System** — Asynchronous asset loading and caching
- **Audio System** — OpenAL or minimal software mixer
- **Networking** — UDP/TCP transport for multiplayer
- **AbyssEditor** — Separate editor application on engine APIs
