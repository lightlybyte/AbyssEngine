# AbyssEngine 2026.12

[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://isocpp.org/)
[![Vulkan 1.3](https://img.shields.io/badge/Graphics-Vulkan%201.3-orange.svg)](https://www.vulkan.org/)
[![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux-lightgrey.svg)](https://github.com/lightlybyte/AbyssEngine)
[![License: DSAL](https://img.shields.io/badge/License-DSAL-green.svg)](LICENSE)
[![Version: 2026.12](https://img.shields.io/badge/Version-2026.12-blue.svg)](https://github.com/lightlybyte/AbyssEngine/releases)

> **AbyssEngine** — A high-performance, general-purpose game engine written in C++20 with Vulkan 1.3 rendering, featuring a custom tiered memory system, rigid-body physics with CCD, automatic culling, shadow mapping, and anticheat hardening. Game code can be written in **C/C++** or in **Ferrite** — a C-like language that transpiles to high-performance C++.

---

## Highlights

| Feature | Description |
|---|---|
| **Versioning** | `yyyy.mm` scheme (e.g. `2026.12`) — see `include/abyss/version.h` |
| **Languages** | C/C++ directly, or Ferrite (transpiles to C++) |
| **Renderer** | Vulkan 1.3, shadow maps (directional/point/spot), frustum culling, instancing |
| **Physics** | Rigid bodies, spatial-hash broad phase, impulse solver, CCD, sleep islands |
| **Memory** | Tiered allocators: arena (frame), pool (fixed blocks), stack (LIFO), leak tracker |
| **Anticheat** | FNV-1a checksums, XOR-obfuscated values, heartbeat, input-delta validation |

---

## Quick Start

### Build with CMake (recommended)

```bash
# Clone the repository
git clone https://github.com/lightlybyte/AbyssEngine.git
cd AbyssEngine

# Configure (requires GLFW3 and Vulkan SDK)
cmake -S . -B build -G Ninja

# Build in Release mode
cmake --build build --config Release

# Run the example
./build/abyss_example
```

### Build with legacy Python system

```bash
python Compile.py
```

### Using Ferrite

Ferrite source files use the `.ferrite` extension and transpile to C++ header/source pairs:

```ferrite
// example.ferrite
fn add(a: i32, b: i32) -> i32 {
    return a + b;
}

fn main() -> i32 {
    let x: i32 = 42;
    let y: i32 = add(x, 8);
    return y;
}
```

Build the transpiler tool with `-DABYSS_BUILD_TOOLS=ON`, then:

```bash
./build/ferritec example.ferrite example
# Produces example.h and example.cpp
```

---

## Architecture

```
include/abyss/
├── version.h        # 2026.12 version (yyyy.mm)
├── core/core.h      # Engine types, lifecycle, Result
├── memory/memory.h  # Arena / Pool / Stack / Tracker
├── physics/physics.h# Rigid-body physics (CCD, sleeping)
├── render/renderer.h# Vulkan renderer + shadows + culling
├── anticheat/anticheat.h # Integrity hardening
source/abyss/        # Implementation .cpp files
ferrite/             # Ferrite language transpiler
  include/ferrite/ferrite.h
  src/ferrite.cpp
CMakeLists.txt       # CMake build
Compile.py           # Legacy Python build
```

### Memory System

Tiered allocators scoped to subsystem/frame:
- **Arena** — bump-pointer, bulk reset per frame
- **Pool** — fixed-size blocks, O(1) alloc/free, no fragmentation
- **Stack** — LIFO temporaries with marker-based free
- **Tracker** (debug) — leak detection + allocation records

### Physics

- Rigid bodies: sphere, box, plane, capsule
- Broad phase: uniform spatial hash
- Narrow phase: SAT for boxes, exact sphere/plane tests
- Impulse solver: iterative with friction + restitution + Baumgarte stabilization
- CCD (continuous collision detection) for fast movers
- Sleep islands + sleep timer for inactive bodies

### Renderer

- Vulkan 1.3 with validation layers in debug builds
- Shadow mapping: directional (CSM), point, spot
- Automatic culling: frustum sphere/AABB test per render object
- Camera frustum extraction + plane tests

### Anticheat

- Per-frame heartbeat timestamps
- Input delta validation (speedhack / teleport detection)
- FNV-1a checksums on protected values
- XOR-obfuscated critical globals via template
- Module signature scanning (code-section integrity)

---

## License

AbyssEngine is distributed under the **Dynami Source-Available License (DSAL) v2.0**.

This is **not** an OSI-approved open-source license. It permits personal, educational, and non-commercial use. Commercial distribution, monetisation, and other restricted activities require express written authorisation from the licensor.

See [LICENSE](LICENSE) for the complete terms.

---

## Security

See [SECURITY.md](SECURITY.md) for our security policy and vulnerability disclosure process.

---

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines on how to contribute to AbyssEngine.

---

## Acknowledgements

AbyssEngine incorporates or references third-party components:
- **Vulkan SDK** — LunarG
- **GLFW** — glfw/glfw
- **GLM** — g-truc/glm
- **Dear ImGui** — ocornut/imgui

Each component remains subject to its own licence. See individual source files and `include/` / `lib/` for notices.