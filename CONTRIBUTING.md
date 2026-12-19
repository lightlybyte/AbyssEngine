# Contributing to AbyssEngine

Thank you for your interest in contributing to **AbyssEngine**!

AbyssEngine is a high-performance, general-purpose game engine written in C++20 with Vulkan 1.3 rendering. Contributions should focus on improving stability, performance, maintainability, and cross-platform compatibility.

---

## Before Contributing

- Review the [README](README.md) and the [DSAL v2.0 license](LICENSE).
- Check existing issues and pull requests before starting work.
- For large changes, open an issue or discussion first to describe the proposed work.
- Keep contributions focused and avoid unrelated changes.

---

## What You Can Contribute

Contributions may include:

- Bug fixes and stability improvements.
- Performance optimizations (with reproducible measurements).
- Compatibility improvements for Windows and Linux.
- Improvements to documentation.
- Renderer, physics, memory, or anticheat subsystem improvements.
- Ferrite language transpiler enhancements.

New features should fit the project's goals and technical direction.

---

## Development Guidelines

- Follow the existing code style and project structure.
- Keep changes small, focused, and easy to review.
- Avoid introducing unnecessary dependencies.
- Do not include generated files, build artifacts, or unrelated formatting changes.
- Clearly document non-obvious behavior and complex implementation details.
- Do not claim performance improvements without measurements or reproducible evidence.

---

## Getting Started

### Prerequisites

- **C++20-compatible compiler** (GCC 10+, Clang 12+, MSVC 2019+)
- **CMake 3.16+**
- **Vulkan SDK** (bundled in `vulkansdk/` or system install)
- **GLFW3** (system install — `vcpkg install glfw3` or `apt install libglfw3-dev`)
- **GLM** (header-only — place in `lib/glm/`)

### Build

```bash
cmake -S . -B build -G Ninja
cmake --build build --config Release
```

---

## Submitting a Contribution

1. Fork the repository and create a branch for your changes.
2. Make your changes.
3. Build and test the affected components.
4. Review your changes for unrelated edits, regressions, and formatting issues.
5. Submit a pull request describing:
   - What changed.
   - Why the change is needed.
   - How it was tested.
   - Any known limitations or compatibility considerations.

For bug fixes, include reproduction steps and relevant logs or error messages when possible.

### Branch Naming

Use descriptive prefixes: `feature/`, `fix/`, `perf/`, `docs/`, `refactor/`, `test/`.

### Commit Messages

Follow conventional commit style:

```
type(scope): short description

Body (optional)

Footer (optional: Breaking Change, closes #issue)
```

Example: `feat(renderer): add directional shadow mapping`

---

## Reporting Bugs

When reporting a bug, provide as much of the following information as possible:

- Operating system and version.
- CPU, GPU, and available RAM.
- AbyssEngine version or commit.
- Steps to reproduce the issue.
- Expected behavior and actual behavior.
- Relevant logs, screenshots, or crash information.

Remove private information from logs before posting them.

---

## Security

If you discover a security vulnerability, please see [SECURITY.md](SECURITY.md) for our disclosure process. Do **not** create public issues for security vulnerabilities.

---

## License and Contributions

By submitting a contribution, you confirm that you have the right to submit it and that it complies with the project's **Dynami Source-Available License (DSAL) v2.0**.

Contributions are subject to the terms of that license. Review [LICENSE](LICENSE) before contributing. You retain ownership of your original contributions but grant the maintainer a perpetual, irrevocable, worldwide, royalty-free, non-exclusive licence to use, modify, and distribute them as part of AbyssEngine.

---

## Questions

For questions about contributing, open a repository issue or discussion.
