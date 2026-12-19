# Ferrite Language

Ferrite is a statically-typed, C-like scripting language designed for use with AbyssEngine. It is transpiled to C++ for integration with the engine's C++ core.

## Overview

| Property | Value |
|----------|-------|
| Paradigm | Imperative, procedural |
| Type system | Static, nominal |
| Target | C++ (via transpilation) |
| Runtime | AbyssEngine C++ core |
| File extension | `.ft` |

## Tooling

The Ferrite transpiler (`ferritec`) reads `.ft` source files and generates C++ header and implementation files:

```bash
ferritec input.ft -o output.h output.cpp
```

## Language Reference

### Types

| Type | Size | Description |
|------|------|-------------|
| `i32` | 32-bit | Signed integer |
| `u32` | 32-bit | Unsigned integer |
| `f32` | 32-bit | Floating point |
| `f64` | 64-bit | Double precision float |
| `bool` | 1-bit | Boolean |
| `void` | — | No return value |

### Variables

```ferrite
let x: i32 = 42;
let pi: f32 = 3.14;
let flag: bool = true;
```

Variables are immutable by default. Use `mut` for mutable:

```ferrite
let mut counter: i32 = 0;
counter = counter + 1;
```

### Functions

```ferrite
func add(a: i32, b: i32) -> i32 {
    return a + b;
}

func greet(name: string) -> void {
    print("Hello, " + name);
}
```

### Control Flow

```ferrite
if (x > 0) {
    // positive branch
} else if (x < 0) {
    // negative branch
} else {
    // zero branch
}

for (let i: i32 = 0; i < 10; i = i + 1) {
    // loop body
}

while (condition) {
    // loop body
}
```

## Transpilation Pipeline

```
Ferrite Source (.ft)
    │
    ▼
┌─────────────┐
│   Lexer     │  → Tokens
└─────────────┘
    │
    ▼
┌─────────────┐
│   Parser    │  → AST
└─────────────┘
    │
    ▼
┌─────────────┐
│ CodeGen     │  → C++ (.h + .cpp)
└─────────────┘
```

## Implementation Status

| Component | Status |
|-----------|--------|
| Lexer | ✅ Implemented |
| Parser | ✅ Implemented |
| AST | ✅ Implemented |
| Code Generation | ✅ Implemented |
| Semantic Analysis | ⚠️ Partial (planned) |
| Type Checking | ⚠️ Partial (planned) |
| Diagnostics | ⚠️ Partial (planned) |
| Automated Tests | ❌ Not yet |
| Stable Code Generation | ✅ Basic |

## Next Steps for Ferrite

1. **Semantic Analysis** — Symbol table, scope resolution, undeclared variable detection
2. **Type Checking** — Type compatibility, implicit/explicit conversions
3. **Diagnostics** — Error/warning messages with source locations
4. **Automated Tests** — Unit tests for lexer, parser, codegen
5. **Stable Code Generation** — Verify generated C++ compiles and runs correctly

## Example

```ferrite
// physics_example.ft
func applyGravity(body: BodyRef, dt: f32) -> void {
    let mut vel = body.linearVelocity;
    vel = vel + body.gravity * dt;
    body.linearVelocity = vel;
}

func updatePhysics(dt: f32) -> void {
    for (let i: i32 = 0; i < bodyCount; i = i + 1) {
        applyGravity(bodies[i], dt);
    }
}
```

Transpiles to C++ that can be called from the AbyssEngine core.

## Building Ferrite

```bash
cmake -S . -B build -DABYSS_ENABLE_WINDOWING=OFF
cmake --build build --target ferritec --config Release
```

The transpiler is built as part of the core library when `ABYSS_ENABLE_WINDOWING=OFF`.
