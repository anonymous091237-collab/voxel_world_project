#pragma once
#include <SDL2/SDL.h>

class ConfigManager;

struct DebugStats {
    // Performance
    float fps = 0.0f;
    float frameTimeMs = 0.0f;
    float deltaTime = 0.0f;

    // Player / Camera
    float posX = 0.0f;
    float posY = 0.0f;
    float posZ = 0.0f;
    float yaw = 0.0f;
    float pitch = 0.0f;
    float fov = 0.0f;
    float velX = 0.0f;
    float velY = 0.0f;
    float velZ = 0.0f;
    bool onGround = false;

    // World
    int renderDistance = 0;
    int loadedChunks = 0;
    int dirtyChunks = 0;
    int meshUpdatesThisFrame = 0;

    // Physics
    bool bodyCollision = false;
    bool headCollision = false;
    bool feetCollision = false;
    bool inWater = false;

    // Rendering
    bool wireframe = false;
    bool ambientOcclusion = false;
};

class DebugUI {
public:
    void Init(SDL_Window* window, SDL_GLContext glContext);
    void Shutdown();

    void ProcessEvent(const SDL_Event& event);

    void BeginFrame();
    void Render(DebugStats& stats, ConfigManager& config);

    bool IsVisible() const { return m_visible; }
    void Toggle() { m_visible = !m_visible; }

    bool WantsCaptureMouse() const;
    bool WantsCaptureKeyboard() const;
    bool IsMouseOverUI() const { return m_mouseOverUI; }

private:
    bool m_visible = false;
    bool m_mouseOverUI = false;

    void DrawPerformanceWindow(DebugStats& stats);
    void DrawPlayerWindow(DebugStats& stats);
    void DrawWorldWindow(DebugStats& stats);
    void DrawRenderingWindow(DebugStats& stats);
    void DrawConfigWindow(ConfigManager& config);
};
