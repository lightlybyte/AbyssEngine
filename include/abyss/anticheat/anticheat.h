#pragma once
// ---------------------------------------------------------------------------
// abyss/anticheat/anticheat.h — Anti-cheat / integrity hardening
// ---------------------------------------------------------------------------

#include <abyss/core/core.h>

#include <cstdint>
#include <vector>
#include <string>
#include <array>
#include <functional>

namespace abyss::anticheat {

// ---------------------------------------------------------------------------
// Integrity check result
// ---------------------------------------------------------------------------

enum class CheckResult : u32 {
    Ok,
    Failed,
    Skipped,
};

// ---------------------------------------------------------------------------
// Obfuscated value template — XOR obfuscation for critical data
// ---------------------------------------------------------------------------

template<typename T, T Key>
class Obfuscated {
public:
    Obfuscated() : m_encrypted(T(0)) {}
    explicit Obfuscated(T value) : m_encrypted(value ^ Key) {}

    operator T() const { return static_cast<T>(m_encrypted ^ Key); }
    Obfuscated& operator=(T value) { m_encrypted = static_cast<T>(value ^ Key); return *this; }

private:
    T m_encrypted;
};

// ---------------------------------------------------------------------------
// Anticheat subsystem
// ---------------------------------------------------------------------------

class Anticheat {
public:
    Anticheat();
    ~Anticheat();

    Anticheat(const Anticheat&) = delete;
    Anticheat& operator=(const Anticheat&) = delete;

    void init();
    void shutdown();

    // Call once per frame
    void frame();

    // Check integrity of critical code regions (signature scanning)
    CheckResult verifyModuleIntegrity();

    // Validate input deltas to prevent speedhack / teleport manipulation
    bool validateInputDelta(f32 deltaTime, f32 maxDeltaTime = 0.25f);

    // Register a protected value that gets obfuscated / integrity-checked
    template<typename T>
    void protectValue(T* valuePtr, T expectedValue) {
        ProtectedValue pv;
        pv.ptr = valuePtr;
        pv.expected = expectedValue;
        pv.checksum = computeChecksum(valuePtr, sizeof(T));
        m_protectedValues.push_back(pv);
    }

    // Check all protected values
    CheckResult checkProtectedValues();

    // Heartbeat for server-authoritative validation
    void setHeartbeat(u64 timestamp);
    u64 getHeartbeat() const;
    bool heartbeatStale(u64 serverTime, u64 maxAgeMs = 5000);

    bool isEnabled() const { return m_enabled; }
    void setEnabled(bool enabled) { m_enabled = enabled; }

    u32 violationCount() const { return m_violationCount; }

private:
    struct ProtectedValue {
        void* ptr = nullptr;
        u64 expected = 0;
        u64 checksum = 0;
    };

    static u64 computeChecksum(const void* data, usize size);

    bool m_enabled = true;
    u64 m_heartbeat = 0;
    u32 m_violationCount = 0;
    std::vector<ProtectedValue> m_protectedValues;

    // Code section signatures (filled at init)
    std::vector<std::pair<std::string, u64>> m_moduleSignatures;
};

// ---------------------------------------------------------------------------
// Global anticheat instance
// ---------------------------------------------------------------------------

Anticheat& gAnticheat();

// Convenience macros
#define ABYSS_PROTECT_VALUE(ptr, expected) abyss::anticheat::gAnticheat().protectValue(ptr, expected)
#define ABYSS_CHECK_INTEGRITY() abyss::anticheat::gAnticheat().checkProtectedValues()
#define ABYSS_VALIDATE_DT(dt) abyss::anticheat::gAnticheat().validateInputDelta(dt)

} // namespace abyss::anticheat