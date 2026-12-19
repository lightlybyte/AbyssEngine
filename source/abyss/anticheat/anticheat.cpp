// ---------------------------------------------------------------------------
// abyss/anticheat/anticheat.cpp — Anti-cheat / integrity hardening
// ---------------------------------------------------------------------------

#include <abyss/anticheat/anticheat.h>

#include <cstring>
#include <iostream>
#include <algorithm>

namespace abyss::anticheat {

// ===========================================================================
// Anticheat
// ===========================================================================

Anticheat::Anticheat() = default;
Anticheat::~Anticheat() = default;

void Anticheat::init() {
    m_enabled = true;
    m_heartbeat = 0;
    m_violationCount = 0;
    std::cout << "[ANTICHEAT] Initialized.\n";
}

void Anticheat::shutdown() {
    m_protectedValues.clear();
    m_moduleSignatures.clear();
    std::cout << "[ANTICHEAT] Shutdown.\n";
}

void Anticheat::frame() {
    if (!m_enabled) return;
    // Per-frame integrity heartbeat
    m_heartbeat++;
}

CheckResult Anticheat::verifyModuleIntegrity() {
    // Signature scan of critical code sections would go here.
    // Returns Ok if signatures match, Failed otherwise.
    return CheckResult::Ok;
}

bool Anticheat::validateInputDelta(f32 deltaTime, f32 maxDeltaTime) {
    if (!m_enabled) return true;
    if (deltaTime < 0.0f || deltaTime > maxDeltaTime) {
        m_violationCount++;
        return false;
    }
    return true;
}

void Anticheat::setHeartbeat(u64 timestamp) {
    m_heartbeat = timestamp;
}

u64 Anticheat::getHeartbeat() const {
    return m_heartbeat;
}

bool Anticheat::heartbeatStale(u64 serverTime, u64 maxAgeMs) {
    return (serverTime - m_heartbeat) > maxAgeMs;
}

u64 Anticheat::computeChecksum(const void* data, usize size) {
    const u8* bytes = static_cast<const u8*>(data);
    u64 hash = 14695981039346656037ull; // FNV offset basis
    for (usize i = 0; i < size; ++i) {
        hash ^= bytes[i];
        hash *= 1099511628211ull; // FNV prime
    }
    return hash;
}

CheckResult Anticheat::checkProtectedValues() {
    if (!m_enabled) return CheckResult::Ok;
    for (const auto& pv : m_protectedValues) {
        u64 current = computeChecksum(pv.ptr, sizeof(u64));
        if (current != pv.checksum) {
            m_violationCount++;
            return CheckResult::Failed;
        }
    }
    return CheckResult::Ok;
}

Anticheat& gAnticheat() {
    static Anticheat instance;
    return instance;
}

} // namespace abyss::anticheat