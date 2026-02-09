#include "debug_ui.h"

#include "config_manager.h"
#include <cstdio>
#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl2.h"

void DebugUI::Init(SDL_Window* window, SDL_GLContext glContext) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

    ImGui::StyleColorsDark();

    ImGuiStyle& style = ImGui::GetStyle();
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
        style.WindowRounding = 0.0f;
        style.Colors[ImGuiCol_WindowBg].w = 1.0f;
    }

    ImGui_ImplSDL2_InitForOpenGL(window, glContext);
    ImGui_ImplOpenGL3_Init("#version 430");
}

void DebugUI::Shutdown() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
}

void DebugUI::ProcessEvent(const SDL_Event& event) {
    // InputManager only calls this when focus == UI, so no guard needed
    ImGui_ImplSDL2_ProcessEvent(&event);
}

void DebugUI::BeginFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
}

void DebugUI::Render(DebugStats& stats, ConfigManager& config) {
    if (m_visible) {
        ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(),
                                     ImGuiDockNodeFlags_PassthruCentralNode);

        DrawPerformanceWindow(stats);
        DrawPlayerWindow(stats);
        DrawWorldWindow(stats);
        DrawRenderingWindow(stats);
        DrawConfigWindow(config);

        m_mouseOverUI = ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow) ||
                        ImGui::IsAnyItemHovered() || ImGui::IsAnyItemActive();
    } else {
        m_mouseOverUI = false;
    }

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    ImGuiIO& io = ImGui::GetIO();
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
        SDL_Window* backupWindow = SDL_GL_GetCurrentWindow();
        SDL_GLContext backupContext = SDL_GL_GetCurrentContext();
        ImGui::UpdatePlatformWindows();
        ImGui::RenderPlatformWindowsDefault();
        SDL_GL_MakeCurrent(backupWindow, backupContext);
    }
}

bool DebugUI::WantsCaptureMouse() const {
    return ImGui::GetIO().WantCaptureMouse;
}

bool DebugUI::WantsCaptureKeyboard() const {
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
    ImGui::Text("FOV: %.1f", stats.fov);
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

void DebugUI::DrawConfigWindow(ConfigManager& config) {
    ImGui::Begin("Config");

    ImGui::Text("Window");
    int width = config.Window().width;
    int height = config.Window().height;
    if (ImGui::InputInt("Width", &width)) {
        config.Window().width = width;
    }
    if (ImGui::InputInt("Height", &height)) {
        config.Window().height = height;
    }
    ImGui::Checkbox("Fullscreen", &config.Window().fullscreen);
    ImGui::Checkbox("VSync", &config.Window().vsync);
    ImGui::Text("Restart required for window settings.");

    ImGui::Separator();
    ImGui::Text("Camera");
    ImGui::SliderFloat("FOV", &config.Camera().fov, 10.0f, 120.0f);
    ImGui::SliderFloat("Zoom FOV", &config.Camera().zoomFov, 5.0f, 60.0f);
    ImGui::SliderFloat("Mouse Sensitivity", &config.Camera().mouseSensitivity, 0.01f, 1.0f);

    ImGui::Separator();
    ImGui::Text("Rendering");
    ImGui::SliderInt("Render Distance", &config.Render().renderDistance, 2, 64);
    ImGui::Checkbox("Ambient Occlusion", &config.Render().ambientOcclusion);
    float sky[3] = { config.Render().skyColor.r, config.Render().skyColor.g, config.Render().skyColor.b };
    if (ImGui::ColorEdit3("Sky Color", sky)) {
        config.Render().skyColor = { sky[0], sky[1], sky[2] };
    }
    ImGui::SliderFloat("Crosshair Size", &config.Render().crosshairSize, 2.0f, 40.0f);
    ImGui::Text("Restart required for render distance/crosshair size.");

    ImGui::Separator();
    ImGui::Text("World");
    ImGui::InputScalar("Seed", ImGuiDataType_U64, &config.World().seed);

    static char savePath[256] = {};
    static bool savePathInit = false;
    if (!savePathInit || config.World().savePath != savePath) {
        std::snprintf(savePath, sizeof(savePath), "%s", config.World().savePath.c_str());
        savePathInit = true;
    }
    if (ImGui::InputText("Save Path", savePath, sizeof(savePath))) {
        config.World().savePath = savePath;
    }
    ImGui::Text("Restart required for world settings.");

    ImGui::Separator();
    if (ImGui::Button("Save Config")) {
        config.Save();
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset Defaults")) {
        config.ResetToDefaults();
        savePathInit = false;
    }

    ImGui::End();
}
