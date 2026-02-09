#include "debug_ui.h"

#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl2.h"

void DebugUI::Init(SDL_Window* window, SDL_GLContext glContext) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    ImGui::StyleColorsDark();

    ImGui_ImplSDL2_InitForOpenGL(window, glContext);
    ImGui_ImplOpenGL3_Init("#version 430");
}

void DebugUI::Shutdown() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
}

void DebugUI::ProcessEvent(const SDL_Event& event) {
    if (SDL_GetRelativeMouseMode())
        return;
    ImGui_ImplSDL2_ProcessEvent(&event);
}

void DebugUI::BeginFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
}

void DebugUI::Render(DebugStats& stats) {
    if (!m_visible) {
        m_mouseOverUI = false;
        ImGui::EndFrame();
        return;
    }

    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(),
                                 ImGuiDockNodeFlags_PassthruCentralNode);

    DrawPerformanceWindow(stats);
    DrawPlayerWindow(stats);
    DrawWorldWindow(stats);
    DrawRenderingWindow(stats);

    m_mouseOverUI = ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow) ||
                    ImGui::IsAnyItemHovered() || ImGui::IsAnyItemActive();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

bool DebugUI::WantsCaptureMouse() const {
    if (SDL_GetRelativeMouseMode())
        return false;
    return ImGui::GetIO().WantCaptureMouse;
}

bool DebugUI::WantsCaptureKeyboard() const {
    if (SDL_GetRelativeMouseMode())
        return false;
    return ImGui::GetIO().WantCaptureKeyboard;
}

void DebugUI::DrawPerformanceWindow(DebugStats& stats) {
    static float fpsHistory[120] = {};
    static int fpsOffset = 0;

    fpsHistory[fpsOffset] = stats.fps;
    fpsOffset = (fpsOffset + 1) % 120;

    ImGui::Begin("Performance");
    ImGui::Text("FPS: %.1f", stats.fps);
    ImGui::Text("Frame: %.2f ms", stats.frameTimeMs);
    ImGui::PlotLines("##fps", fpsHistory, 120, fpsOffset, nullptr, 0.0f, 240.0f, ImVec2(0, 60));
    ImGui::End();
}

void DebugUI::DrawPlayerWindow(DebugStats& stats) {
    ImGui::Begin("Player");
    ImGui::Text("Pos:  %.1f  %.1f  %.1f", stats.posX, stats.posY, stats.posZ);
    ImGui::Text("Vel:  %.1f  %.1f  %.1f", stats.velX, stats.velY, stats.velZ);
    ImGui::Text("Yaw: %.1f   Pitch: %.1f", stats.yaw, stats.pitch);
    ImGui::SliderFloat("FOV", &stats.fov, 10.0f, 120.0f);
    ImGui::Text("On Ground: %s", stats.onGround ? "yes" : "no");
    ImGui::Separator();
    ImGui::Text("Collisions");
    ImGui::Text("  Body: %s  Head: %s  Feet: %s  Water: %s",
                stats.bodyCollision ? "Y" : "N",
                stats.headCollision ? "Y" : "N",
                stats.feetCollision ? "Y" : "N",
                stats.inWater ? "Y" : "N");
    ImGui::End();
}

void DebugUI::DrawWorldWindow(DebugStats& stats) {
    ImGui::Begin("World");
    ImGui::Text("Render Distance: %d", stats.renderDistance);
    ImGui::Text("Loaded Chunks:   %d", stats.loadedChunks);
    ImGui::Text("Dirty Chunks:    %d", stats.dirtyChunks);
    ImGui::Text("Mesh Updates:    %d", stats.meshUpdatesThisFrame);
    ImGui::End();
}

void DebugUI::DrawRenderingWindow(DebugStats& stats) {
    ImGui::Begin("Rendering");
    ImGui::Checkbox("Wireframe", &stats.wireframe);
    ImGui::Checkbox("Ambient Occlusion", &stats.ambientOcclusion);
    ImGui::End();
}
