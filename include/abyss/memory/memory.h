#pragma once
// ---------------------------------------------------------------------------
// abyss/memory/memory.h — High-performance tiered memory system
// ---------------------------------------------------------------------------

#include <abyss/core/core.h>

#include <cstdlib>
#include <cstring>
#include <new>
#include <mutex>
#include <unordered_map>
#include <string>
#include <atomic>
#include <cassert>

namespace abyss::memory {

// ---------------------------------------------------------------------------
// Configuration
// ---------------------------------------------------------------------------

constexpr usize kDefaultAlignment   = 16;
constexpr usize kMaxArenaSize       = 256ull * 1024 * 1024;
constexpr usize kFrameArenaSize     = 64ull * 1024 * 1024;
constexpr usize kPoolMinBlockSize   = 16;
constexpr usize kPoolMaxBlockSize   = 4096;
constexpr usize kPoolBlockCount     = 1024;

// ---------------------------------------------------------------------------
// Allocation tracking (debug builds)
// ---------------------------------------------------------------------------

#ifdef ABYSS_DEBUG
struct AllocRecord {
    void*   ptr      = nullptr;
    usize   size     = 0;
    usize   alignment= 0;
    const char* file = nullptr;
    int     line     = 0;
    const char* func = nullptr;
};

class Tracker {
public:
    static Tracker& instance();
    void registerAlloc(void* ptr, usize size, usize alignment,
                       const char* file, int line, const char* func);
    void registerFree(void* ptr);
    usize totalAllocated() const;
    usize allocationCount() const;
    void dumpLeaks() const;
    void shutdown();
private:
    std::mutex m_mutex;
    std::unordered_map<void*, AllocRecord> m_records;
    std::atomic<usize> m_totalAllocated{0};
    std::atomic<usize> m_allocationCount{0};
};
#define ABYSS_TRACK_ALLOC(p, s, a) abyss::memory::Tracker::instance().registerAlloc(p, s, a, __FILE__, __LINE__, __FUNCTION__)
#define ABYSS_TRACK_FREE(p)  abyss::memory::Tracker::instance().registerFree(p)
#else
#define ABYSS_TRACK_ALLOC(p, s, a) ((void)0)
#define ABYSS_TRACK_FREE(p)  ((void)0)
#endif

// ---------------------------------------------------------------------------
// Aligned allocation helpers
// ---------------------------------------------------------------------------

inline usize alignUp(usize value, usize alignment) {
    return (value + alignment - 1) & ~(alignment - 1);
}

inline bool isPow2(usize x) { return x != 0 && (x & (x - 1)) == 0; }

// ---------------------------------------------------------------------------
// Arena allocator — bump-pointer, fast allocation, bulk deallocation
// ---------------------------------------------------------------------------

class Arena {
public:
    Arena(usize capacity = kFrameArenaSize, usize alignment = kDefaultAlignment);
    ~Arena();

    Arena(const Arena&) = delete;
    Arena& operator=(const Arena&) = delete;

    void* allocate(usize size, usize alignment = kDefaultAlignment);

    void reset();

    usize capacity() const { return m_capacity; }
    usize used() const { return m_offset; }
    usize remaining() const { return m_capacity - m_offset; }
    bool empty() const { return m_offset == 0; }

private:
    u8*  m_buffer    = nullptr;
    usize m_capacity = 0;
    usize m_offset   = 0;
    usize m_alignment = kDefaultAlignment;
};

// ---------------------------------------------------------------------------
// Pool allocator — fixed-size blocks, O(1) alloc/free, no fragmentation
// ---------------------------------------------------------------------------

class Pool {
public:
    Pool(usize blockSize, usize blockCount, usize alignment = kDefaultAlignment);
    ~Pool();

    Pool(const Pool&) = delete;
    Pool& operator=(const Pool&) = delete;

    void* allocate();
    void deallocate(void* ptr);

    usize blockSize() const { return m_blockSize; }
    usize blockCount() const { return m_blockCount; }
    usize available() const { return m_freeCount; }

private:
    struct Node { Node* next = nullptr; };

    u8*  m_buffer     = nullptr;
    usize m_blockSize = 0;
    usize m_blockCount = 0;
    usize m_alignment = kDefaultAlignment;
    Node* m_freeList  = nullptr;
    usize m_freeCount = 0;
    std::mutex m_mutex;
};

// ---------------------------------------------------------------------------
// Stack allocator — LIFO, temporary allocations within a scope
// ---------------------------------------------------------------------------

class StackAllocator {
public:
    StackAllocator(usize capacity = kFrameArenaSize);
    ~StackAllocator();

    StackAllocator(const StackAllocator&) = delete;
    StackAllocator& operator=(const StackAllocator&) = delete;

    void* allocate(usize size, usize alignment = kDefaultAlignment);

    usize mark() const { return m_offset; }
    void freeToMarker(usize marker);

    void reset() { m_offset = 0; }

    usize capacity() const { return m_capacity; }
    usize used() const { return m_offset; }

private:
    u8*  m_buffer    = nullptr;
    usize m_capacity = 0;
    usize m_offset   = 0;
};

// ---------------------------------------------------------------------------
// Memory context — scopes allocations to a subsystem / frame
// ---------------------------------------------------------------------------

class MemoryContext {
public:
    MemoryContext();
    ~MemoryContext();

    void* alloc(usize size, usize alignment = kDefaultAlignment);
    void* allocPooled(usize size);
    void* allocTemp(usize size, usize alignment = kDefaultAlignment);

    void beginFrame();
    void endFrame();
    void reset();

    usize totalAllocated() const;

private:
    Arena m_frameArena;
    StackAllocator m_tempStack;
    std::vector<Pool*> m_pools;
    std::mutex m_poolMutex;
};

// ---------------------------------------------------------------------------
// Global contexts
// ---------------------------------------------------------------------------

MemoryContext& globalContext();
MemoryContext& frameContext();

// ---------------------------------------------------------------------------
// Convenience allocation functions
// ---------------------------------------------------------------------------

template<typename T, typename... Args>
inline T* makeNew(Args&&... args) {
    void* mem = std::malloc(sizeof(T));
    if (!mem) throw std::bad_alloc();
    return new (mem) T(std::forward<Args>(args)...);
}

template<typename T>
inline void deleteObj(T* obj) {
    if (!obj) return;
    obj->~T();
    std::free(obj);
}

template<typename T>
inline T* arenaAllocNew(Arena& arena, usize count = 1) {
    return static_cast<T*>(arena.allocate(sizeof(T) * count, alignof(T)));
}

} // namespace abyss::memory