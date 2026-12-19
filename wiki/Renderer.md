# Renderer

AbyssEngine's renderer is a Vulkan 1.3 graphics pipeline built on top of GLFW for windowing. The renderer is optional — the core library compiles without it (`ABYSS_ENABLE_WINDOWING=OFF`).

## Architecture

```
Renderer
├── VulkanContext       # Instance, device, physical device
├── Swapchain           # Images, image views, framebuffers
├── RenderPass          # Render pass, depth attachment (pending)
├── CommandPool         # Command buffer allocation
├── SyncObjects         # Semaphores, fences
├── Pipeline            # Graphics pipeline (pending)
├── DescriptorSet       # Descriptor management (pending)
├── Mesh                # GPU mesh uploads (pending)
├── Texture             # GPU texture uploads (pending)
├── FrustumCulling      # Sphere/AABB culling ✅
└── ShadowMaps          # Directional/point/spot declarations ✅
```

## Implemented Features

### Vulkan Context
- Instance creation with validation layers (debug)
- Physical device selection (discrete GPU preferred)
- Logical device with graphics + present queues
- Debug messenger for validation callbacks

### Swapchain
- Swapchain creation with surface format and present mode selection
- Image views and framebuffers for each swapchain image
- Present with semaphore signaling

### Command Buffers
- Command pool creation
- Command buffer allocation and recording
- Begin/end frame lifecycle

### Synchronization
- Image available semaphore
- Render finished semaphore
- In-flight fences per frame

### Frustum Culling
Sphere and AABB frustum culling for render objects:

```cpp
// Sphere frustum test
bool visible = frustum.intersects(sphereCenter, sphereRadius);

// AABB frustum test
bool visible = frustum.intersects(aabbMin, aabbMax);
```

### Shadow Maps
Declarations for directional, point, and spot light shadow maps (infrastructure ready).

## Pending Implementation

The following features are **not yet implemented** and represent the next phase of renderer development:

| Feature | Status | Description |
|---------|--------|-------------|
| Depth attachment | ❌ | Depth-stencil image and render pass attachment |
| Depth testing | ❌ | Depth compare and write in pipeline |
| Graphics pipeline | ❌ | Vertex/fragment shaders, input assembly, rasterizer |
| Draw calls | ❌ | `vkCmdDrawIndexed` command recording |
| Mesh uploads | ❌ | GPU vertex/index buffer creation and staging |
| Texture uploads | ❌ | GPU texture/image creation and sampler |
| Descriptor sets | ❌ | Uniform buffers, sampler descriptors |
| Swapchain recreation | ❌ | Handle window resize and surface changes |
| Resource cleanup | ⚠️ Partial | Destroy order defined but not all resources tracked |

## Usage

```cpp
Renderer renderer;
renderer.init(window, width, height);

while (!glfwWindowShouldClose(window)) {
    glfwPollEvents();

    renderer.beginFrame();
    // Record draw commands (pending implementation)
    renderer.endFrame();

    renderer.present();
}

renderer.cleanup();
```

## Build Requirements

To build the renderer, you need:

| Dependency | Windows | Linux |
|------------|---------|-------|
| Vulkan SDK | VulkanSDK-1.3.x | `libvulkan-dev` |
| GLFW3 | `glfw3` (system) | `libglfw3-dev` |
| CMake | 3.22+ | 3.22+ |

```bash
cmake -S . -B build -DABYSS_ENABLE_WINDOWING=ON
cmake --build build --config Release
```

## Resource Cleanup Order

Resources are destroyed in reverse order of creation to avoid Vulkan validation errors:

1. Swapchain (framebuffers, image views)
2. Command pool
3. Sync objects (semaphores, fences)
4. Device
5. Surface
6. Instance

## Known Issues

- No depth testing — objects render without depth sorting
- No draw call recording — renderer does not issue draw commands
- No swapchain recreation — window resize may cause presentation errors
- No GPU resource staging — mesh/texture data remains in CPU memory

## Future Work

1. Implement depth-stencil attachment and depth testing
2. Create graphics pipeline with vertex/fragment shaders
3. Implement mesh and texture upload with staging buffers
4. Add descriptor set layout and pipeline layout
5. Implement draw call recording per frame
6. Add swapchain recreation on window resize
7. Complete resource cleanup tracking (all Vulkan objects destroyed)
