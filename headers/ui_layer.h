#pragma once
#include "input_layer.h"
#include "debug_ui.h"

class UILayer : public InputLayer {
public:
    UILayer(DebugUI& ui) : m_ui(ui) {}

    bool OnRawEvent(const SDL_Event& e) override {
        // In UI focus mode, always forward to ImGui
        m_ui.ProcessEvent(e);
        return m_ui.WantsCaptureMouse() || m_ui.WantsCaptureKeyboard();
    }

    bool OnAction(const ActionEvent& /*ae*/) override {
        // Reserved for future UI-mode actions
        return false;
    }

    void ToggleDebugUI()       { m_ui.Toggle(); }
    bool IsDebugVisible() const { return m_ui.IsVisible(); }
    bool IsMouseOverUI()  const { return m_ui.IsMouseOverUI(); }

private:
    DebugUI& m_ui;
};
