#pragma once
// ---------------------------------------------------------------------------
// abyss/render/renderer.h — High-performance Vulkan renderer
// Shadows, automatic culling, instancing
// ---------------------------------------------------------------------------

#include <abyss/core/core.h>

#include <cstdint>
#include <vector>
#include <string>
#include <unordered_map>
#include <memory>

struct GLFWwindow;

namespace abyss::render {

// ---------------------------------------------------------------------------
// Render resources
// ---------------------------------------------------------------------------

struct Mesh {
    u32 id = UINT32_MAX;
    // GPU buffers would be created here
};

struct Texture {
    u32 id = UINT32_MAX;
};

struct Material {
    u32 id = UINT32_MAX;
    Vec4 baseColor = {1, 1, 1, 1};
    f32 metallic = 0.0f;
    f32 roughness = 0.5f;
    u32 albedoTexture = UINT32_MAX;
    u32 normalTexture = UINT32_MAX;
    u32 metallicRoughnessTexture = UINT32_MAX;
};

// ---------------------------------------------------------------------------
// Renderable object (what gets drawn)
// ---------------------------------------------------------------------------

struct RenderObject {
    u32 id = UINT32_MAX;
    u32 mesh = UINT32_MAX;
    u32 material = UINT32_MAX;
    Mat4 transform = Mat4(1.0f);
    u32 instanceCount = 1;
    u32 instanceOffset = 0;
    bool visible = true;
    bool castShadow = true;
    bool receiveShadow = true;
    // Culling
    Vec3 boundsCenter = {0, 0, 0};
    Vec3 boundsExtent = {0.5f, 0.5f, 0.5f};
};

// ---------------------------------------------------------------------------
// Light
// ---------------------------------------------------------------------------

struct Light {
    u32 id = UINT32_MAX;
    enum Type : u8 { Directional, Point, Spot };
    Type type = Directional;
    Vec3 color = {1, 1, 1};
    f32 intensity = 1.0f;
    Vec3 position = {0, 0, 0};
    Vec3 direction = {0, 0, -1};
    f32 range = 50.0f;
    f32 innerCutoff = glm::cos(glm::radians(12.5f));
    f32 outerCutoff = glm::cos(glm::radians(17.5f));
    bool castShadow = true;
};

// ---------------------------------------------------------------------------
// Camera
// ---------------------------------------------------------------------------

struct Camera {
    Mat4 view = Mat4(1.0f);
    Mat4 projection = Mat4(1.0f);
    Mat4 viewProjection = Mat4(1.0f);
    Vec3 position = {0, 0, 5};
    Vec3 forward = {0, 0, -1};
    Vec3 up = {0, 1, 0};
    f32 fov = glm::radians(60.0f);
    f32 aspect = 16.0f / 9.0f;
    f32 nearPlane = 0.1f;
    f32 farPlane = 1000.0f;

    void updateMatrices();
    bool sphereInFrustum(const Vec3& center, f32 radius) const;
    bool aabbInFrustum(const Vec3& center, const Vec3& extent) const;

private:
    Vec4 m_frustumPlanes[6];
    void extractFrustumPlanes();
};

// ---------------------------------------------------------------------------
// Shadow system
// ---------------------------------------------------------------------------

struct ShadowConfig {
    bool enabled = true;
    u32 directionalMapSize = 2048;
    u32 pointMapSize = 1024;
    u32 spotMapSize = 1024;
    f32 cascadeCount = 4;
    f32 cascadeSplits[4] = {0.0625f, 0.125f, 0.25f, 0.5f};
    f32 bias = 0.002f;
    f32 normalOffsetBias = 0.025f;
    f32 darkness = 0.6f;
};

enum class ShadowMapType : u8 {
    Directional,
    Point,
    Spot,
};

// ---------------------------------------------------------------------------
// Renderer
// ---------------------------------------------------------------------------

class Renderer {
public:
    Renderer();
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool init(GLFWwindow* window, u32 width, u32 height);
    void shutdown();

    // Frame
    void beginFrame(const Camera& camera);
    void endFrame();
    void present();

    // Resources
    u32 createMesh(void* vertices, usize vertexCount, usize vertexStride,
                   u32* indices, usize indexCount);
    u32 createTexture(const void* pixels, i32 width, i32 height,
                      bool srgb = true);
    u32 createMaterial(const Material& mat);
    u32 createLight(const Light& light);

    // Objects
    u32 addRenderObject(const RenderObject& obj);
    void updateRenderObject(u32 id, const RenderObject& obj);
    void removeRenderObject(u32 id);
    void setObjectVisible(u32 id, bool visible);

    // Camera / lights
    void setCamera(const Camera& camera);
    void addLight(const Light& light);
    void clearLights();

    // Shadow configuration
    void setShadowConfig(const ShadowConfig& cfg);
    const ShadowConfig& shadowConfig() const { return m_shadowConfig; }

    // Culling stats (QoL / debug)
    u32 culledCount() const { return m_culledCount; }
    u32 drawnCount() const { return m_drawnCount; }

    bool isInitialized() const { return m_initialized; }

private:
    void update();
    void cullObjects();
    void renderShadowMaps();
    void renderGBuffer();
    void renderForward();
    void renderUI();

    void createShadowResources();
    void updateDirectionalShadowMatrices();
    void updatePointShadowMatrices(u32 lightId);
    void updateSpotShadowMatrices(u32 lightId);

    struct Impl;
    std::unique_ptr<Impl> m_impl;

    Camera m_camera;
    ShadowConfig m_shadowConfig;

    std::vector<RenderObject> m_objects;
    std::unordered_map<u32, usize> m_objectIndex;
    std::vector<Light> m_lights;
    std::unordered_map<u32, usize> m_lightIndex;

    std::vector<Mesh> m_meshes;
    std::vector<Texture> m_textures;
    std::vector<Material> m_materials;

    u32 m_culledCount = 0;
    u32 m_drawnCount = 0;
    bool m_initialized = false;
    bool m_shadowDirty = true;
    bool m_cullDirty = true;
};

} // namespace abyss::render