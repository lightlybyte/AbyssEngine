# CI/CD

AbyssEngine uses GitHub Actions for continuous integration and deployment. The CI pipeline validates builds across Windows and Linux, runs tests, and enforces code quality.

## Pipeline Overview

```
Push/PR
    │
    ▼
┌─────────────┐
│ Windows     │  Build with MSVC/MinGW
│ Build       │  Test core library
└─────────────┘
    │
    ▼
┌─────────────┐
│ Linux       │  Build with GCC/Clang
│ Build       │  Test core library
└─────────────┘
    │
    ▼
┌─────────────┐
│ Tests       │  Unit and integration tests
│ Coverage    │  Code coverage report
└─────────────┘
```

## Workflow Files

CI workflows are defined in `.github/workflows/` (to be created).

## Build Matrix

| Job | OS | Compiler | Build Type | Features |
|-----|-----|----------|------------|----------|
| windows-msvc | windows-latest | MSVC 19.30+ | Release | Core + Windowing |
| windows-mingw | windows-latest | MinGW-w64 | Release | Core only |
| linux-gcc | ubuntu-latest | GCC 11+ | Release | Core + Windowing |
| linux-clang | ubuntu-latest | Clang 13+ | Release | Core + Windowing |
| debug | ubuntu-latest | GCC 11+ | Debug | Core + ABYSS_DEBUG |

## Steps

1. **Checkout** — Clone repository
2. **Setup Dependencies** — Install compiler, CMake, GLFW3, Vulkan SDK
3. **Configure** — Run CMake with appropriate options
4. **Build** — Compile all targets
5. **Test** — Run unit/integration tests (when `ABYSS_BUILD_TESTS=ON`)
6. **Upload Artifacts** — Store binaries for release

## Example Workflow (Windows)

```yaml
name: Windows Build

on: [push, pull_request]

jobs:
  build:
    runs-on: windows-latest
    steps:
      - uses: actions/checkout@v4
      - name: Install Dependencies
        run: |
          # Install GLFW3, Vulkan SDK
      - name: Configure
        run: cmake -S . -B build -DABYSS_ENABLE_WINDOWING=ON
      - name: Build
        run: cmake --build build --config Release
```

## Example Workflow (Linux)

```yaml
name: Linux Build

on: [push, pull_request]

jobs:
  build:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Install Dependencies
        run: |
          sudo apt-get update
          sudo apt-get install -y libglfw3-dev libvulkan-dev vulkan-validation-layers cmake g++
      - name: Configure
        run: cmake -S . -B build -DABYSS_ENABLE_WINDOWING=ON
      - name: Build
        run: cmake --build build
```

## Test Coverage

When `ABYSS_BUILD_TESTS=ON`, the CI runs:

| Test Type | Coverage | Status |
|-----------|----------|--------|
| Memory allocator tests | Arena, Pool, Stack | ⚠️ Planned |
| Physics collision tests | Sphere, Box, Plane | ⚠️ Planned |
| Renderer tests | Vulkan init, swapchain | ⚠️ Planned |
| Ferrite transpiler tests | Lexer, parser, codegen | ⚠️ Planned |

## Release Process

1. Tag release: `git tag v2026.12`
2. Push tag: `git push origin v2026.12`
3. CI builds binaries for all platforms
4. Create GitHub Release with artifacts
5. Update version in `include/abyss/version.h`

## Versioning

AbyssEngine uses `yyyy.mm` versioning:
- **2026.12** — December 2026 release
- Version defined in `include/abyss/version.h`
- Integrated across headers, build scripts, and documentation

## Code Quality

CI enforces:
- Zero compiler warnings (treated as errors)
- Memory leak detection in debug builds (`ABYSS_DEBUG`)
- Build success on all matrix configurations
