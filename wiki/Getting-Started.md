# Getting Started

This guide walks you through building AbyssEngine from source, setting up your development environment, and running your first example.

## Prerequisites

| Dependency | Version | Required | Notes |
|------------|---------|----------|-------|
| C++ Compiler | GCC 11+, Clang 13+, MSVC 19.30+ | Yes | C++20 support required |
| CMake | 3.22+ | Yes | Build system |
| GLFW3 | 3.3+ | Optional | Windowing/input (system-installed) |
| Vulkan SDK | 1.3+ | Optional | Renderer pipeline |
| GLM | bundled | No | Local copy in `third_party/` |
| Git | 2.0+ | Yes | Version control |

## Building the Core Library (Standalone)

The core library (`libabyss_core.a`) compiles without any external dependencies beyond a C++20 compiler:

```bash
git clone https://github.com/lightlybyte/AbyssEngine.git
cd AbyssEngine

cmake -S . -B build -DABYSS_ENABLE_WINDOWING=OFF
cmake --build build --config Release
```

This produces `build/libabyss_core.a`, which you can link against your own application.

## Building with Windowing and Rendering

To build the full engine including the Vulkan renderer and GLFW windowing:

### Windows

```bash
cmake -S . -B build -DABYSS_ENABLE_WINDOWING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Requires system-installed GLFW3 and Vulkan SDK. Link targets:
- `ferritec.exe` — Ferrite transpiler
- `abyss_example.exe` — Example application

### Linux

```bash
# Install dependencies (Ubuntu/Debian example)
sudo apt-get install libglfw3-dev libvulkan-dev vulkan-validation-layers

cmake -S . -B build -DABYSS_ENABLE_WINDOWING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Link targets:
- `libferritec` / `ferritec` — Ferrite transpiler
- `libabyss_example` / `abyss_example` — Example application

## CMake Options

| Option | Default | Description |
|--------|---------|-------------|
| `ABYSS_ENABLE_WINDOWING` | `ON` | Enable GLFW windowing and Vulkan renderer |
| `ABYSS_BUILD_EXAMPLES` | `ON` | Build example applications |
| `ABYSS_BUILD_TESTS` | `OFF` | Build unit/integration tests |
| `ABYSS_ENABLE_CC_D` | `OFF` | Enable debug memory tracking (ABYSS_DEBUG) |
| `CMAKE_BUILD_TYPE` | `Release` | Build configuration |

## Running the Example

```bash
# From the build directory
./abyss_example          # Linux
abyss_example.exe        # Windows
```

The example initializes the engine, runs a physics step with a few bodies, and renders a frame through the Vulkan pipeline.

## Using the Ferrite Transpiler

```bash
# Transpile a Ferrite source file
ferritec input.ft -o output.h output.cpp
```

See [Ferrite Language](Ferrite-Language.md) for language reference.

## Troubleshooting

| Issue | Solution |
|-------|----------|
| `undefined reference to WinMain` (Windows) | Ensure `ferritec` target links as console application, not GUI |
| `glfw3 not found` | Install GLFW3 system-wide or set `CMAKE_PREFIX_PATH` |
| `Vulkan header not found` | Install Vulkan SDK or set `VULKAN_SDK` environment variable |
| Link errors on Linux | Ensure `-lGLFW` and `-lvulkan` are available |

## Next Steps

- Read the [Architecture](Architecture.md) overview
- Explore the [Memory System](Memory-System.md) allocators
- Review the [Physics System](Physics-System.md) collision pipeline
- Check out the [Ferrite Language](Ferrite-Language.md) transpiler
