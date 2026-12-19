#pragma once
// ---------------------------------------------------------------------------
// abyss/core/core.h — AbyssEngine core types and engine interface
// ---------------------------------------------------------------------------

#include <abyss/version.h>

#include <cstdint>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>
#include <array>
#include <functional>
#include <stdexcept>
#include <chrono>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

// ---------------------------------------------------------------------------
// Fundamental types
// ---------------------------------------------------------------------------

namespace abyss {

using i8   = std::int8_t;
using i16  = std::int16_t;
using i32  = std::int32_t;
using i64  = std::int64_t;
using u8   = std::uint8_t;
using u16  = std::uint16_t;
using u32  = std::uint32_t;
using u64  = std::uint64_t;
using f32  = float;
using f64  = double;
using usize = std::size_t;

using Vec2  = glm::vec2;
using Vec3  = glm::vec3;
using Vec4  = glm::vec4;
using Mat3  = glm::mat3;
using Mat4  = glm::mat4;
using Quat  = glm::quat;

using TimePoint = std::chrono::high_resolution_clock::time_point;
using Duration  = std::chrono::high_resolution_clock::duration;

// ---------------------------------------------------------------------------
// Engine result / error handling
// ---------------------------------------------------------------------------

enum class Result : u32 {
    Ok             = 0,
    Failed         = 1,
    OutOfMemory    = 2,
    InvalidArgument= 3,
    NotInitialized = 4,
    AlreadyInitialized = 5,
    Unsupported    = 6,
    FileNotFound   = 7,
    DeviceLost     = 8,
};

[[nodiscard]] inline bool abyss_succeeded(Result r) { return r == Result::Ok; }
[[nodiscard]] inline bool abyss_failed(Result r)    { return r != Result::Ok; }

// ---------------------------------------------------------------------------
// Engine lifecycle
// ---------------------------------------------------------------------------

class Engine {
public:
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    static Result init();
    static void shutdown();

    static bool isInitialized();

    static f64 time();
    static f64 deltaTime();

    // Entry point for game code (C++ or Ferrite)
    static int runGameMain(int argc, char** argv);

private:
    static bool s_initialized;
    static TimePoint s_startTime;
    static TimePoint s_lastFrame;
    static f64 s_deltaTime;
};

} // namespace abyss