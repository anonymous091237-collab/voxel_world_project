#pragma once
#include <glm/glm.hpp>
#include <string>

struct WindowCfg {
    int  width      = 1000;
    int  height     = 800;
    bool fullscreen = false;
    bool vsync      = false;
};

struct CameraCfg {
    float fov              = 90.0f;
    float zoomFov          = 10.0f;
    float mouseSensitivity = 0.1f;
};

struct RenderCfg {
    int   renderDistance   = 16;
    bool  ambientOcclusion = true;
    glm::vec3 skyColor     = {0.5f, 0.7f, 0.9f};
    float crosshairSize    = 10.0f;
};

struct WorldCfg {
    unsigned long long seed = 4455616236ULL;
    std::string savePath    = "dependencies/saves/myworld";
};

class ConfigManager {
public:
    void Load(const std::string& path = "dependencies/data/config.json");
    void Save() const;
    void ResetToDefaults();

    const WindowCfg& Window() const { return m_window; }
    WindowCfg&       Window()       { return m_window; }

    const CameraCfg& Camera() const { return m_camera; }
    CameraCfg&       Camera()       { return m_camera; }

    const RenderCfg& Render() const { return m_render; }
    RenderCfg&       Render()       { return m_render; }

    const WorldCfg&  World()  const { return m_world; }
    WorldCfg&        World()        { return m_world; }

private:
    std::string m_filePath;
    WindowCfg m_window;
    CameraCfg m_camera;
    RenderCfg m_render;
    WorldCfg  m_world;
};
