// ---------------------------------------------------------------------------
// abyss/memory/memory.cpp — Tiered memory system implementation
// ---------------------------------------------------------------------------

#include <abyss/memory/memory.h>

#include <iostream>
#include <algorithm>

// Platform-specific aligned allocation
#include <cstdlib>

namespace {
#ifdef _WIN32
static void* alignedAllocPlatform(std::size_t alignment, std::size_t size) {
    std::size_t alignedSize = (size + alignment - 1) & ~(alignment - 1);
    return _aligned_malloc(alignedSize, alignment);
}
static void alignedFreePlatform(void* ptr) { _aligned_free(ptr); }
#else
static void* alignedAllocPlatform(std::size_t alignment, std::size_t size) {
    return aligned_alloc(alignment, size);
}
static void alignedFreePlatform(void* ptr) { std::free(ptr); }
#endif
} // anonymous namespace

namespace abyss::memory {

// ===========================================================================
// Tracker
// ===========================================================================

#ifdef ABYSS_DEBUG

Tracker& Tracker::instance() {
    static Tracker t;
    return t;
}

void Tracker::registerAlloc(void* ptr, usize size, usize alignment,
                            const char* file, int line, const char* func) {
    std::lock_guard<std::mutex> lock(m_mutex);
    AllocRecord rec;
    rec.ptr = ptr; rec.size = size; rec.alignment = alignment;
    rec.file = file; rec.line = line; rec.func = func;
    m_records[ptr] = rec;
    m_totalAllocated += size;
    m_allocationCount += 1;
}

void Tracker::registerFree(void* ptr) {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_records.find(ptr);
    if (it != m_records.end()) {
        m_totalAllocated -= it->second.size;
        m_allocationCount -= 1;
        m_records.erase(it);
    }
}

usize Tracker::totalAllocated() const { return m_totalAllocated.load(); }
usize Tracker::allocationCount() const { return m_allocationCount.load(); }

void Tracker::dumpLeaks() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_records.empty()) {
        std::cout << "[MEMORY] No leaks detected.\n";
        return;
    }
    std::cout << "[MEMORY] LEAK DETECTED: " << m_records.size() << " unfreed allocation(s)\n";
    for (const auto& [ptr, rec] : m_records) {
        std::cout << "  " << rec.file << ":" << rec.line << " "
                  << rec.size << " bytes at " << ptr << "\n";
    }
}

void Tracker::shutdown() {
    dumpLeaks();
}

#endif // ABYSS_DEBUG

// ===========================================================================
// Arena
// ===========================================================================

Arena::Arena(usize capacity, usize alignment)
    : m_capacity(capacity), m_offset(0), m_alignment(alignment) {
    m_buffer = static_cast<u8*>(alignedAllocPlatform(alignment, capacity));
    if (!m_buffer) {
        throw std::bad_alloc();
    }
}

Arena::~Arena() {
    if (m_buffer) alignedFreePlatform(m_buffer);
}

void* Arena::allocate(usize size, usize alignment) {
    if (alignment == 0) alignment = kDefaultAlignment;
    if (!isPow2(alignment)) alignment = kDefaultAlignment;

    usize alignedOffset = alignUp(m_offset, alignment);
    usize needed = alignedOffset + size;
    if (needed > m_capacity) {
#ifdef ABYSS_DEBUG
        ABYSS_TRACK_ALLOC(nullptr, size, alignment);
#endif
        return nullptr;
    }

    void* ptr = m_buffer + alignedOffset;
    m_offset = needed;

#ifdef ABYSS_DEBUG
    ABYSS_TRACK_ALLOC(ptr, size, alignment);
#endif
    return ptr;
}

void Arena::reset() {
    m_offset = 0;
}

// ===========================================================================
// Pool
// ===========================================================================

Pool::Pool(usize blockSize, usize blockCount, usize alignment)
    : m_blockSize(blockSize), m_blockCount(blockCount), m_alignment(alignment), m_freeList(nullptr), m_freeCount(0) {
    m_blockSize = alignUp(blockSize, alignment);
    if (m_blockSize < sizeof(Node)) m_blockSize = sizeof(Node);

    usize totalSize = m_blockSize * blockCount;
    m_buffer = static_cast<u8*>(alignedAllocPlatform(alignment, totalSize));
    if (!m_buffer) {
        throw std::bad_alloc();
    }

    Node* head = nullptr;
    for (usize i = blockCount; i-- > 0;) {
        Node* node = reinterpret_cast<Node*>(m_buffer + i * m_blockSize);
        node->next = head;
        head = node;
    }
    m_freeList = head;
    m_freeCount = blockCount;
}

Pool::~Pool() {
    if (m_buffer) alignedFreePlatform(m_buffer);
}

void* Pool::allocate() {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_freeList) return nullptr;
    Node* node = m_freeList;
    m_freeList = node->next;
    m_freeCount--;
#ifdef ABYSS_DEBUG
    ABYSS_TRACK_ALLOC(node, m_blockSize, m_alignment);
#endif
    return node;
}

void Pool::deallocate(void* ptr) {
    if (!ptr) return;
#ifdef ABYSS_DEBUG
    ABYSS_TRACK_FREE(ptr);
#endif
    std::lock_guard<std::mutex> lock(m_mutex);
    Node* node = static_cast<Node*>(ptr);
    node->next = m_freeList;
    m_freeList = node;
    m_freeCount++;
}

// ===========================================================================
// StackAllocator
// ===========================================================================

StackAllocator::StackAllocator(usize capacity)
    : m_capacity(capacity), m_offset(0) {
    m_buffer = static_cast<u8*>(alignedAllocPlatform(kDefaultAlignment, capacity));
    if (!m_buffer) {
        throw std::bad_alloc();
    }
}

StackAllocator::~StackAllocator() {
    if (m_buffer) alignedFreePlatform(m_buffer);
}

void* StackAllocator::allocate(usize size, usize alignment) {
    if (alignment == 0) alignment = kDefaultAlignment;
    usize alignedOffset = alignUp(m_offset, alignment);
    usize needed = alignedOffset + size;
    if (needed > m_capacity) return nullptr;

    void* ptr = m_buffer + alignedOffset;
    m_offset = needed;
#ifdef ABYSS_DEBUG
    ABYSS_TRACK_ALLOC(ptr, size, alignment);
#endif
    return ptr;
}

void StackAllocator::freeToMarker(usize marker) {
    if (marker > m_offset) marker = m_offset;
    m_offset = marker;
}

// ===========================================================================
// MemoryContext
// ===========================================================================

MemoryContext::MemoryContext()
    : m_frameArena(kFrameArenaSize, kDefaultAlignment),
      m_tempStack(kFrameArenaSize) {}

MemoryContext::~MemoryContext() {
    reset();
    for (auto* p : m_pools) delete p;
    m_pools.clear();
}

void* MemoryContext::alloc(usize size, usize alignment) {
    return m_frameArena.allocate(size, alignment);
}

void* MemoryContext::allocPooled(usize size) {
    std::lock_guard<std::mutex> lock(m_poolMutex);
    usize blockSize = alignUp(size, kDefaultAlignment);
    if (blockSize < kPoolMinBlockSize) blockSize = kPoolMinBlockSize;
    if (blockSize > kPoolMaxBlockSize) blockSize = kPoolMaxBlockSize;

    for (auto* p : m_pools) {
        if (p->blockSize() == blockSize) {
            void* ptr = p->allocate();
            if (ptr) return ptr;
            break;
        }
    }

    Pool* p = new Pool(blockSize, kPoolBlockCount, kDefaultAlignment);
    m_pools.push_back(p);
    return p->allocate();
}

void* MemoryContext::allocTemp(usize size, usize alignment) {
    return m_tempStack.allocate(size, alignment);
}

void MemoryContext::beginFrame() {}

void MemoryContext::endFrame() {
    m_frameArena.reset();
    m_tempStack.reset();
}

void MemoryContext::reset() {
    m_frameArena.reset();
    m_tempStack.reset();
}

usize MemoryContext::totalAllocated() const {
    return m_frameArena.used() + m_tempStack.used();
}

// ===========================================================================
// Global contexts
// ===========================================================================

MemoryContext& globalContext() {
    static MemoryContext ctx;
    return ctx;
}

MemoryContext& frameContext() {
    thread_local MemoryContext ctx;
    return ctx;
}

} // namespace abyss::memory