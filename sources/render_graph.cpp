#include "render_graph.h"
#include <algorithm>

void RenderGraph::AddPass(RenderPass pass) {
    m_passes.push_back(std::move(pass));
}

void RenderGraph::RemovePass(const std::string &name) {
    m_passes.erase(
        std::remove_if(m_passes.begin(), m_passes.end(),
                       [&](const RenderPass &p) { return p.name == name; }),
        m_passes.end());
}

void RenderGraph::SetPassEnabled(const std::string &name, bool enabled) {
    for (auto &p : m_passes)
        if (p.name == name)
            p.enabled = enabled;
}

void RenderGraph::Clear() {
    m_passes.clear();
}

void RenderGraph::Execute(const FrameContext &ctx) {
    for (auto &pass : m_passes) {
        if (!pass.enabled)
            continue;
        ApplyState(pass.state);
        pass.execute(ctx);
    }
}

void RenderGraph::ApplyState(const PassState &s) {
    // Depth
    if (s.depthTest) {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(s.depthFunc);
    } else {
        glDisable(GL_DEPTH_TEST);
    }
    glDepthMask(s.depthWrite ? GL_TRUE : GL_FALSE);

    // Blend
    if (s.blend) {
        glEnable(GL_BLEND);
        glBlendFunc(s.blendSrc, s.blendDst);
    } else {
        glDisable(GL_BLEND);
    }

    // Cull
    if (s.cullFace) {
        glEnable(GL_CULL_FACE);
        glCullFace(s.cullMode);
    } else {
        glDisable(GL_CULL_FACE);
    }

    // Polygon mode
    glPolygonMode(GL_FRONT_AND_BACK, s.polygonMode);

    // Line width
    glLineWidth(s.lineWidth);
}
