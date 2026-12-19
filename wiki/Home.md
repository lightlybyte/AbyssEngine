# AbyssEngine

**AbyssEngine v2026.12** — A reliable, general-purpose C++20 game engine with a dual-language model (C++ core + Ferrite scripting), clean CMake build, and professional cross-platform tooling.

## Overview

AbyssEngine is designed for correctness, modularity, performance, and cross-platform compatibility over superficial features. Every subsystem is built to be demonstrable, tested, and documented — nothing is claimed as implemented until it works.

### Design Principles

| Principle | Description |
|-----------|-------------|
| **Correctness first** | Memory allocators, physics collision, and renderer pipelines are verified with assertions and leak detection |
| **Modularity** | Core library compiles standalone; windowing/rendering are optional CMake features (`ABYSS_ENABLE_WINDOWING`) |
| **Performance** | Arena/Pool/Stack allocators, spatial hash broadphase, and fixed-timestep physics with sub-stepping |
| **Cross-platform** | Builds on Windows and Linux; portable dependency discovery via CMake; system-installed GLFW3 with local GLM |
| **No unclaimed features** | Features are only documented when demonstrably functional |

## Engine Modules

```
include/abyss/
├── core/          # Engine lifecycle, types, versioning
├── memory/        # Arena, Pool, Stack allocators + debug tracker
├── physics/       # Rigid body dynamics, spatial hash broadphase, CCD
├── render/        # Vulkan 1.3 rendering pipeline
└── anticheat/     # Integrity and anti-tamper utilities

source/abyss/
├── main.cpp       # Engine entry point
├── core/          # Engine lifecycle implementation
├── memory/        # Allocator implementations
├── physics/       # Physics simulation implementation
├── render/        # Vulkan renderer implementation
└── anticheat/     # Anticheat implementation
```

## Quick Start

### Prerequisites
- **C++20 compiler** (GCC 11+, Clang 13+, MSVC 19.30+)
- **CMake 3.22+**
- **GLFW3** (system-installed, optional for core-only builds)
- **Vulkan SDK** (optional, for renderer builds)
- **Git**

### Build

```bash
# Clone the repository
git clone https://github.com/lightlybyte/AbyssEngine.git
cd AbyssEngine

# Configure and build core library only
cmake -S . -B build -DABYSS_ENABLE_WINDOWING=OFF
cmake --build build --config Release

# Build with windowing/rendering
cmake -S . -B build -DABYSS_ENABLE_WINDOWING=ON
cmake --build build --config Release
```

### Output

| Target | Description |
|--------|-------------|
| `libabyss_core.a` | Core engine static library |
| `ferritec.exe` | Ferrite language transpiler |
| `abyss_example.exe` | Example application (requires GLFW3) |

## Documentation

- [Getting Started](Getting-Started.md) — Build, setup, and first steps
- [Architecture](Architecture.md) — Module design and lifecycles
- [Memory System](Memory-System.md) — Allocators and tracking
- [Physics System](Physics-System.md) — Collision, broadphase, CCD
- [Renderer](Renderer.md) — Vulkan pipeline and draw calls
- [Ferrite Language](Ferrite-Language.md) — Transpiler and scripting

## Project Stats

- **Version:** 2026.12
- **Language:** C++20 (core), Ferrite (scripting)
- **Build System:** CMake
- **Rendering API:** Vulkan 1.3 (optional)
- **Windowing:** GLFW3 (optional)
- **Math:** GLM (local)

## License

MIT License. See [LICENSE](../../LICENSE) for details.

## Community

- [Contributing Guidelines](../../CONTRIBUTING.md)
- [Security Policy](../../SECURITY.md)
- [Issues](https://github.com/lightlybyte/AbyssEngine/issues)
