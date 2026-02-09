#pragma once
#include "input_action.h"
#include "action_event.h"
#include "input_layer.h"
#include <SDL2/SDL.h>
#include <unordered_map>
#include <string>

class UILayer;
class GameplayLayer;

enum class FocusState : uint8_t {
    Gameplay,   // mouse captured, game gets all input
    UI          // mouse free, ImGui/debug windows get input
};

class InputManager {
public:
    void Init();

    // --- Binding table ---
    void Bind(Action action, SDL_Keycode key);
    void BindMouse(Action action, uint8_t button);
    void LoadBindings(const std::string& path);
    void SaveBindings(const std::string& path);

    // --- Layers (set once at init) ---
    void SetUILayer(UILayer* layer)             { m_uiLayer = layer; }
    void SetGameplayLayer(GameplayLayer* layer) { m_gameplayLayer = layer; }
    void SetMainWindowId(Uint32 id)             { m_mainWindowId = id; }

    // --- Focus ---
    void SetFocus(FocusState f);
    FocusState GetFocus() const { return m_focus; }

    // --- Per-frame interface ---
    void PollAndDispatch();

    // Continuous held-key query (replaces SDL_GetKeyboardState usage)
    bool IsActionHeld(Action action) const;

private:
    FocusState m_focus = FocusState::Gameplay;

    UILayer*       m_uiLayer       = nullptr;
    GameplayLayer* m_gameplayLayer = nullptr;

    // Raw SDL key -> Action lookup
    std::unordered_map<SDL_Keycode, Action> m_keyToAction;
    std::unordered_map<uint8_t, Action>     m_mouseToAction;

    Uint32 m_mainWindowId = 0;

    // Track pressed state for continuous queries
    bool m_actionState[static_cast<size_t>(Action::COUNT)] = {};

    void SetupDefaultBindings();
    bool HandleFocusKeys(const SDL_Event& e);
};
