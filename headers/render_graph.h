#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <functional>
#include <string>
#include <vector>

// Per-pass GL state descriptor
struct PassState {
    // Depth
    bool depthTest   = true;
    bool depthWrite  = true;
    GLenum depthFunc = GL_LEQUAL;

    // Blending
    bool blend     = false;
    GLenum blendSrc = GL_SRC_ALPHA;
    GLenum blendDst = GL_ONE_MINUS_SRC_ALPHA;

    // Face culling
    bool cullFace   = true;
    GLenum cullMode = GL_BACK;

    // Polygon mode
    GLenum polygonMode = GL_FILL;

    // Line width (for outline-type passes)
    float lineWidth = 1.0f;
};

// Shared data visible to all passes, set once per frame
struct FrameContext {
    glm::mat4 view;
    glm::mat4 projection;
    glm::vec3 cameraPos;
    glm::vec3 skyColor;
    int screenWidth;
    int screenHeight;
    float deltaTime;
};

// A single render pass
struct RenderPass {
    std::string name;
    bool enabled = true;
    PassState state;
    std::function<void(const FrameContext &ctx)> execute;
};

// The graph: an ordered list of passes
class RenderGraph {
  public:
    void AddPass(RenderPass pass);
    void RemovePass(const std::string &name);
    void SetPassEnabled(const std::string &name, bool enabled);
    void Clear();

    void Execute(const FrameContext &ctx);

    const std::vector<RenderPass> &GetPasses() const { return m_passes; }
    std::vector<RenderPass> &GetPasses() { return m_passes; }

  private:
    void ApplyState(const PassState &s);
    std::vector<RenderPass> m_passes;
};
