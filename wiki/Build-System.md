# Build System

AbyssEngine uses CMake for cross-platform builds. The build is modular — the core library compiles standalone, while windowing and rendering are optional features.

## Project Structure

```
CMakeLists.txt              # Root build configuration
Compile.py                  # Legacy compile script (deprecated)
include/abyss/              # Public headers
source/abyss/               # Engine source
ferrite/                    # Ferrite transpiler
build/                      # Build output (gitignored)
```

## CMake Options

| Option | Default | Description |
|--------|---------|-------------|
| `ABYSS_ENABLE_WINDOWING` | `ON` | Enable GLFW windowing and Vulkan renderer |
| `ABYSS_BUILD_EXAMPLES` | `ON` | Build example applications |
| `ABYSS_BUILD_TESTS` | `OFF` | Build unit/integration tests |
| `CMAKE_BUILD_TYPE` | `Release` | Build configuration (Debug/Release/RelWithDebInfo) |

## Targets

| Target | Type | Description |
|--------|------|-------------|
| `abyss_core` | STATIC LIB | Core engine library |
| `ferritec` | EXECUTABLE | Ferrite transpiler |
| `abyss_example` | EXECUTABLE | Example application (requires GLFW3) |

## Dependency Discovery

### Portable Discovery

AbyssEngine uses modern CMake patterns for dependency discovery:

```cmake
# GLFW3 — system-installed
find_package(GLFW3 REQUIRED)

# Vulkan — system-installed
find_package(Vulkan REQUIRED)

# GLM — bundled locally
add_subdirectory(third_party/glm)
```

### Dependency Matrix

| Dependency | Source | Required For |
|------------|--------|--------------|
| C++20 compiler | System | Core library |
| CMake 3.22+ | System | Build system |
| GLFW3 | System | Windowing/rendering |
| Vulkan SDK | System | Renderer |
| GLM | Bundled (`third_party/`) | Math types (always) |

## Build Commands

### Clean Build (Core Only)

```bash
cmake -S . -B build -DABYSS_ENABLE_WINDOWING=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

### Clean Build (Full)

```bash
cmake -S . -B build -DABYSS_ENABLE_WINDOWING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

### Debug Build

```bash
cmake -S . -B build-debug -DABYSS_ENABLE_WINDOWING=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug --config Debug
```

### Rebuild

```bash
cmake --build build --target rebuild --config Release
```

### Clean

```bash
cmake --build build --target clean --config Release
```

## Platform-Specific Notes

### Windows (MinGW)

```bash
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Linker flags: `-lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32`

### Windows (MSVC)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

### Linux (GCC/Clang)

```bash
# Install dependencies first
sudo apt-get install libglfw3-dev libvulkan-dev vulkan-validation-layers

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Compiler Flags

Compiler-specific flags are applied automatically based on the detected compiler:

| Compiler | Flags |
|----------|-------|
| GCC/Clang | `-O3 -DNDEBUG -march=native -std=c++20` |
| MSVC | `/O2 /DNDEBUG /std:c++20` |

## Build Artifacts

| Artifact | Location | Description |
|----------|----------|-------------|
| `libabyss_core.a` | `build/` | Core engine static library |
| `ferritec.exe` | `build/` | Ferrite transpiler |
| `abyss_example.exe` | `build/` | Example application |
| `*.pdb` | `build/` | Debug symbols (MSVC) |

## Git Ignore

Build artifacts are excluded from version control via `.gitignore`:

```
build/
*.exe
*.a
*.dll
*.so
*.pdb
CMakeCache.txt
CMakeFiles/
```

## CI Integration

The build is validated by CI on every push. See [CI/CD](CI-CD.md) for details.

## Troubleshooting

| Error | Cause | Solution |
|-------|-------|----------|
| `GLFW3 not found` | GLFW3 not installed | Install system GLFW3 or set `CMAKE_PREFIX_PATH` |
| `Vulkan header not found` | Vulkan SDK not installed | Install Vulkan SDK or set `VULKAN_SDK` |
| `C++20 not supported` | Old compiler | Upgrade to GCC 11+, Clang 13+, or MSVC 19.30+ |
| `undefined reference to WinMain` | Wrong subsystem | Ensure executable targets link as console applications |
