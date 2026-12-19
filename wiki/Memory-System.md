# Memory System

AbyssEngine uses a tiered memory architecture with three allocators and an optional debug tracker. All allocators are header-backed by `include/abyss/memory/memory.h` and implemented in `source/abyss/memory/memory.cpp`.

## Allocators

### Arena

A bump-pointer allocator for frame-scoped or phase-scoped allocations. Memory is reclaimed in bulk via `reset()`.

```cpp
Arena arena(1024 * 1024, 16);  // 1 MB, 16-byte alignment
void* p1 = arena.allocate(256, 16);
void* p2 = arena.allocate(512, 16);
arena.reset();  // Reclaims all allocations
```

**Properties:**
- O(1) allocation — pointer bump only
- No individual deallocation — reset reclaims all
- Thread-unsafe (single-threaded or per-thread arena)
- Alignment handled via `alignUp()`

### Pool

A fixed-size block allocator using a free-list. Ideal for objects of uniform size (particles, render commands, physics contacts).

```cpp
Pool pool(sizeof(Particle), 1000, 16);
Particle* p = static_cast<Particle*>(pool.allocate());
pool.deallocate(p);
```

**Properties:**
- O(1) allocate/deallocate via free-list
- Block size aligned to requested alignment
- Minimum block size = `sizeof(Node)` (for free-list linkage)
- Thread-safe (mutex-protected)

### StackAllocator

A stack-based allocator supporting marker-based deallocation. Useful for temporary scratch space within a frame.

```cpp
StackAllocator stack(64 * 1024);
usize marker = stack.offset();
void* temp = stack.allocate(1024, 16);
// ... use temp ...
stack.freeToMarker(marker);  // Reclaims temp and everything after
```

**Properties:**
- O(1) allocation
- LIFO deallocation via markers
- Thread-unsafe

## MemoryContext

`MemoryContext` combines an arena and stack allocator for per-frame and per-thread temporary memory:

```cpp
MemoryContext& ctx = abyss::memory::frameContext();  // thread_local
void* frameMem = ctx.alloc(1024, 16);      // Frame arena (reset each frame)
void* pooled   = ctx.allocPooled(64);      // Pooled allocation
void* temp     = ctx.allocTemp(256, 16);   // Stack (reset each frame)

ctx.beginFrame();
// ... frame work ...
ctx.endFrame();  // Resets arena and stack
```

**Properties:**
- `globalContext()` — singleton for long-lived allocations
- `frameContext()` — thread_local, reset each frame
- Pools cached by block size for reuse

## Debug Tracker

When `ABYSS_DEBUG` is defined, the `Tracker` records every allocation with source location:

```cpp
#ifdef ABYSS_DEBUG
Tracker::instance().registerAlloc(ptr, size, alignment, __FILE__, __LINE__, __func__);
Tracker::instance().registerFree(ptr);
Tracker::instance().dumpLeaks();  // Prints unfreed allocations
Tracker::instance().shutdown();   // Dump leaks on shutdown
#endif
```

**Properties:**
- Thread-safe (mutex-protected)
- Records erased on free — **no stale tracking records**
- `totalAllocated()` and `allocationCount()` return lock-free counts
- `shutdown()` calls `dumpLeaks()` automatically

## Size and Alignment Handling

All allocators enforce correct size and alignment:

1. **Alignment validation** — `isPow2(alignment)` check; falls back to `kDefaultAlignment` if invalid
2. **Size alignment** — `alignUp()` rounds size/offset to alignment boundary
3. **Minimum block size** — Pool blocks are at least `sizeof(Node)` for free-list storage
4. **Platform abstraction** — `alignedAllocPlatform()` uses `_aligned_malloc`/`_aligned_free` on Windows, `aligned_alloc`/`free` on POSIX

```cpp
// Alignment normalization
if (alignment == 0) alignment = kDefaultAlignment;
if (!isPow2(alignment)) alignment = kDefaultAlignment;

// Aligned offset computation
usize alignedOffset = alignUp(m_offset, alignment);
usize needed = alignedOffset + size;
```

## Usage Guidelines

| Scenario | Recommended Allocator |
|----------|----------------------|
| Per-frame transient data | `MemoryContext::alloc()` (frame arena) |
| Fixed-size objects (particles, commands) | `Pool` |
| Temporary scratch within a function | `StackAllocator` + marker |
| Long-lived engine objects | `globalContext()` or `new` |
| Debug leak hunting | Enable `ABYSS_DEBUG`, use `Tracker` |

## Thread Safety

| Allocator | Thread-Safe | Notes |
|-----------|-------------|-------|
| Arena | No | Use per-thread or external synchronization |
| Pool | Yes | Mutex-protected free-list |
| StackAllocator | No | Use per-thread |
| MemoryContext | Partial | `allocPooled` is mutex-protected; arena/stack are thread_local |
| Tracker | Yes | Mutex-protected record map |

## Performance Characteristics

- **Arena:** ~1-2 ns per allocation (pointer bump)
- **Pool:** ~5-10 ns per allocation (free-list pop)
- **StackAllocator:** ~1-2 ns per allocation (pointer bump)
- **Tracker:** ~50-100 ns per allocation (mutex + map insert)

Disable the tracker in release builds for zero-overhead allocation.
