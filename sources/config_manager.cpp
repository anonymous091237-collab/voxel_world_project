#include "config_manager.h"

#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

void ConfigManager::Load(const std::string& path) {
    m_filePath = path;

    std::ifstream input(path);
    if (!input.is_open()) {
        Save();
        return;
    }

    json j;
    input >> j;

    const json& w = j.value("window", json::object());
    m_window.width      = w.value("width", m_window.width);
    m_window.height     = w.value("height", m_window.height);
    m_window.fullscreen = w.value("fullscreen", m_window.fullscreen);
    m_window.vsync      = w.value("vsync", m_window.vsync);

    const json& c = j.value("camera", json::object());
    m_camera.fov              = c.value("fov", m_camera.fov);
    m_camera.zoomFov          = c.value("zoom_fov", m_camera.zoomFov);
    m_camera.mouseSensitivity = c.value("mouse_sensitivity", m_camera.mouseSensitivity);

    const json& r = j.value("rendering", json::object());
    m_render.renderDistance   = r.value("render_distance", m_render.renderDistance);
    m_render.ambientOcclusion = r.value("ambient_occlusion", m_render.ambientOcclusion);

    if (r.contains("sky_color") && r["sky_color"].is_array() && r["sky_color"].size() == 3) {
        m_render.skyColor.r = r["sky_color"][0].get<float>();
        m_render.skyColor.g = r["sky_color"][1].get<float>();
        m_render.skyColor.b = r["sky_color"][2].get<float>();
    }

    m_render.crosshairSize = r.value("crosshair_size", m_render.crosshairSize);

    const json& world = j.value("world", json::object());
    m_world.seed     = world.value("seed", m_world.seed);
    m_world.savePath = world.value("save_path", m_world.savePath);
}

void ConfigManager::Save() const {
    json j;

    j["window"] = {
        {"width", m_window.width},
        {"height", m_window.height},
        {"fullscreen", m_window.fullscreen},
        {"vsync", m_window.vsync}
    };

    j["camera"] = {
        {"fov", m_camera.fov},
        {"zoom_fov", m_camera.zoomFov},
        {"mouse_sensitivity", m_camera.mouseSensitivity}
    };

    j["rendering"] = {
        {"render_distance", m_render.renderDistance},
        {"ambient_occlusion", m_render.ambientOcclusion},
        {"sky_color", {m_render.skyColor.r, m_render.skyColor.g, m_render.skyColor.b}},
        {"crosshair_size", m_render.crosshairSize}
    };

    j["world"] = {
        {"seed", m_world.seed},
        {"save_path", m_world.savePath}
    };

    std::ofstream output(m_filePath);
    output << j.dump(4) << std::endl;
}

void ConfigManager::ResetToDefaults() {
    ConfigManager defaults;
    defaults.m_filePath = m_filePath;
    *this = defaults;
}
