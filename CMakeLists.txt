# ---------------------------------------------------------------------------
# AbyssEngine 2026.12 — CMake build system
# ---------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.16)
project(AbyssEngine VERSION 2026.12 LANGUAGES C CXX)

set(ABYSS_VERSION_MAJOR 2026)
set(ABYSS_VERSION_MINOR 12)
set(ABYSS_VERSION_PATCH 0)

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------

option(ABYSS_DEBUG "Enable debug build with validation layers" OFF)
option(ABYSS_BUILD_TOOLS "Build Ferrite transpiler tool" ON)

if(ABYSS_DEBUG)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DABYSS_DEBUG -g -O0")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DABYSS_DEBUG -g -O0")
else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -DNDEBUG -march=native")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O3 -DNDEBUG -march=native")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# Vulkan SDK
# ---------------------------------------------------------------------------

set(VULKAN_SDK_DIR "${CMAKE_SOURCE_DIR}/vulkansdk" CACHE PATH "Path to Vulkan SDK")

if(EXISTS "${VULKAN_SDK_DIR}/multiarch/include")
    set(Vulkan_INCLUDE_DIRS "${VULKAN_SDK_DIR}/multiarch/include")
elseif(EXISTS "${VULKAN_SDK_DIR}/include")
    set(Vulkan_INCLUDE_DIRS "${VULKAN_SDK_DIR}/include")
endif()

if(EXISTS "${VULKAN_SDK_DIR}/windows/lib/vulkan-1.lib")
    set(Vulkan_LIBRARY "${VULKAN_SDK_DIR}/windows/lib/vulkan-1.lib")
elseif(EXISTS "${VULKAN_SDK_DIR}/windows/lib/libvulkan-1.a")
    set(Vulkan_LIBRARY "${VULKAN_SDK_DIR}/windows/lib/libvulkan-1.a")
endif()

include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${Vulkan_INCLUDE_DIRS}
    ${ABYSS_GLM_INCLUDE}
    ${ABYSS_GLFW_INCLUDE}
    ${CMAKE_SOURCE_DIR}/ferrite/include
)

# GLFW is a system dependency. Install it before building:
#   Windows: vcpkg install glfw3  or download from https://www.glfw.org/
#   Linux:   apt install libglfw3-dev
option(ABYSS_ENABLE_WINDOWING "Build with GLFW windowing + Vulkan renderer" ON)

# GLM is header-only, expected at lib/glm (downloaded by Compile.py or manually)
set(ABYSS_GLM_INCLUDE ${CMAKE_SOURCE_DIR}/lib/glm)

if(ABYSS_ENABLE_WINDOWING)
    find_package(GLFW3 REQUIRED)
    set(ABYSS_RENDERER_SRC
        source/abyss/render/renderer.cpp
        source/abyss/anticheat/anticheat.cpp
    )
    set(ABYSS_RENDERER_LIBS
        ${Vulkan_LIBRARY}
        ${GLFW3_LIBRARIES}
    )
    set(ABYSS_GLFW_LIB ${GLFW3_LIBRARIES})
    set(ABYSS_GLFW_INCLUDE ${GLFW3_INCLUDE_DIRS})
else()
    set(ABYSS_RENDERER_SRC
        source/abyss/anticheat/anticheat.cpp
    )
    set(ABYSS_RENDERER_LIBS "")
    set(ABYSS_GLFW_LIB "")
    set(ABYSS_GLFW_INCLUDE "")
endif()

link_directories(
    ${CMAKE_SOURCE_DIR}/lib
)
if(ABYSS_ENABLE_WINDOWING)
    link_directories(${GLFW3_LIBRARY_DIRS})
endif()

# ---------------------------------------------------------------------------
# AbyssEngine core library
# ---------------------------------------------------------------------------

add_library(abyss_core STATIC
    source/abyss/core/core.cpp
    source/abyss/memory/memory.cpp
    source/abyss/physics/physics.cpp
    ${ABYSS_RENDERER_SRC}
)

target_link_libraries(abyss_core
    ${ABYSS_RENDERER_LIBS}
)

target_compile_definitions(abyss_core PRIVATE
    ABYSS_VERSION_YEAR=2026
    ABYSS_VERSION_MONTH=12
)

# ---------------------------------------------------------------------------
# Ferrite transpiler tool
# ---------------------------------------------------------------------------

if(ABYSS_BUILD_TOOLS)
    add_executable(ferritec ferrite/src/ferrite.cpp)
    target_link_libraries(ferritec PRIVATE abyss_core)
    target_include_directories(ferritec PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/ferrite/include
    )
endif()

# ---------------------------------------------------------------------------
# Example game
# ---------------------------------------------------------------------------

add_executable(abyss_example source/abyss/main.cpp)
target_link_libraries(abyss_example PRIVATE abyss_core ${ABYSS_GLFW_LIB})

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------

install(TARGETS abyss_core DESTINATION lib)
install(TARGETS abyss_example DESTINATION bin)
if(ABYSS_BUILD_TOOLS)
    install(TARGETS ferritec DESTINATION bin)
endif()