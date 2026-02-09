#include "input_manager.h"
#include "ui_layer.h"
#include "gameplay_layer.h"
#include "imgui.h"
#include <fstream>
#include <iostream>
#include <algorithm>
#include "json.hpp"

using json = nlohmann::json;

void InputManager::Init() {
    SetupDefaultBindings();
    // Try loading user overrides
    LoadBindings("dependencies/data/keybindings.json");
}

void InputManager::SetupDefaultBindings() {
    // Movement
    Bind(Action::MoveForward,  SDLK_w);
    Bind(Action::MoveBackward, SDLK_s);
    Bind(Action::MoveLeft,     SDLK_a);
    Bind(Action::MoveRight,    SDLK_d);
    Bind(Action::Jump,         SDLK_SPACE);
    Bind(Action::Sneak,        SDLK_LSHIFT);
    Bind(Action::Sprint,       SDLK_LCTRL);

    // Toggles
    Bind(Action::TogglePause,      SDLK_ESCAPE);
    Bind(Action::ToggleWireframe,  SDLK_b);
    Bind(Action::ToggleAO,         SDLK_o);
    Bind(Action::ToggleFullscreen, SDLK_F11);
    Bind(Action::ToggleZoom,       SDLK_c);

    // Block interaction
    Bind(Action::PlaceTree, SDLK_t);

    // Debug
    Bind(Action::DebugBoostUp,      SDLK_j);
    Bind(Action::DebugBoostForward, SDLK_h);

    // Mouse
    BindMouse(Action::BreakBlock, SDL_BUTTON_LEFT);
    BindMouse(Action::PlaceBlock, SDL_BUTTON_RIGHT);
}

void InputManager::Bind(Action action, SDL_Keycode key) {
    m_keyToAction[key] = action;
}

void InputManager::BindMouse(Action action, uint8_t button) {
    m_mouseToAction[button] = action;
}

// --- JSON key name helpers ---

static const std::unordered_map<std::string, Action>& ActionNameMap() {
    static const std::unordered_map<std::string, Action> map = {
        {"MoveForward",       Action::MoveForward},
        {"MoveBackward",      Action::MoveBackward},
        {"MoveLeft",          Action::MoveLeft},
        {"MoveRight",         Action::MoveRight},
        {"Jump",              Action::Jump},
        {"Sneak",             Action::Sneak},
        {"Sprint",            Action::Sprint},
        {"BreakBlock",        Action::BreakBlock},
        {"PlaceBlock",        Action::PlaceBlock},
        {"PlaceTree",         Action::PlaceTree},
        {"TogglePause",       Action::TogglePause},
        {"ToggleWireframe",   Action::ToggleWireframe},
        {"ToggleAO",          Action::ToggleAO},
        {"ToggleFullscreen",  Action::ToggleFullscreen},
        {"ToggleZoom",        Action::ToggleZoom},
        {"DebugBoostUp",      Action::DebugBoostUp},
        {"DebugBoostForward", Action::DebugBoostForward},
    };
    return map;
}

static const std::unordered_map<std::string, SDL_Keycode>& KeyNameMap() {
    static const std::unordered_map<std::string, SDL_Keycode> map = {
        {"W", SDLK_w}, {"A", SDLK_a}, {"S", SDLK_s}, {"D", SDLK_d},
        {"Space", SDLK_SPACE}, {"LShift", SDLK_LSHIFT}, {"LCtrl", SDLK_LCTRL},
        {"Escape", SDLK_ESCAPE}, {"B", SDLK_b}, {"O", SDLK_o}, {"T", SDLK_t},
        {"C", SDLK_c}, {"J", SDLK_j}, {"H", SDLK_h},
        {"F3", SDLK_F3}, {"F11", SDLK_F11},
        {"LAlt", SDLK_LALT}, {"RAlt", SDLK_RALT},
    };
    return map;
}

static const std::unordered_map<Action, std::string>& ActionToNameMap() {
    static std::unordered_map<Action, std::string> map = []() {
        std::unordered_map<Action, std::string> m;
        for (const auto& pair : ActionNameMap()) {
            m[pair.second] = pair.first;
        }
        return m;
    }();
    return map;
}

static std::string KeyCodeToName(SDL_Keycode key) {
    for (const auto& pair : KeyNameMap()) {
        if (pair.second == key) return pair.first;
    }
    return std::string();
}

void InputManager::LoadBindings(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        SaveBindings(path);
        std::cout << "Keybindings not found, wrote defaults to " << path << std::endl;
        return;
    }

    try {
        json j = json::parse(file);
        for (auto& [actionName, keyName] : j.items()) {
            auto ait = ActionNameMap().find(actionName);
            if (ait == ActionNameMap().end()) continue;

            std::string val = keyName.get<std::string>();

            // Mouse buttons
            if (val == "Mouse1") {
                BindMouse(ait->second, SDL_BUTTON_LEFT);
                continue;
            }
            if (val == "Mouse2") {
                BindMouse(ait->second, SDL_BUTTON_MIDDLE);
                continue;
            }
            if (val == "Mouse3") {
                BindMouse(ait->second, SDL_BUTTON_RIGHT);
                continue;
            }

            auto kit = KeyNameMap().find(val);
            if (kit != KeyNameMap().end()) {
                Bind(ait->second, kit->second);
            }
        }
        std::cout << "Loaded key bindings from " << path << std::endl;
    } catch (const std::exception& ex) {
        std::cerr << "Failed to parse keybindings: " << ex.what() << std::endl;
    }
}

void InputManager::SaveBindings(const std::string& path) {
    json j;

    for (const auto& pair : ActionToNameMap()) {
        Action action = pair.first;
        const std::string& actionName = pair.second;

        std::string binding;

        for (const auto& mousePair : m_mouseToAction) {
            if (mousePair.second == action) {
                switch (mousePair.first) {
                case SDL_BUTTON_LEFT:
                    binding = "Mouse1";
                    break;
                case SDL_BUTTON_MIDDLE:
                    binding = "Mouse2";
                    break;
                case SDL_BUTTON_RIGHT:
                    binding = "Mouse3";
                    break;
                default:
                    break;
                }
                if (!binding.empty()) break;
            }
        }

        if (binding.empty()) {
            for (const auto& keyPair : m_keyToAction) {
                if (keyPair.second == action) {
                    binding = KeyCodeToName(keyPair.first);
                    if (!binding.empty()) break;
                }
            }
        }

        if (!binding.empty()) {
            j[actionName] = binding;
        }
    }

    std::ofstream out(path);
    if (!out.is_open()) {
        std::cerr << "Failed to write keybindings to " << path << std::endl;
        return;
    }

    out << j.dump(2) << std::endl;
}

// --- Focus management ---

void InputManager::SetFocus(FocusState f) {
    if (m_focus == f) return;

    // Release all held game-actions so nothing stays "stuck"
    std::fill(std::begin(m_actionState), std::end(m_actionState), false);

    // Release all ImGui mouse/key state so it doesn't think
    // a button is still held from the previous focus session
    ImGuiIO& io = ImGui::GetIO();
    io.AddMouseButtonEvent(0, false);
    io.AddMouseButtonEvent(1, false);
    io.AddMouseButtonEvent(2, false);
    io.ClearInputKeys();

    m_focus = f;

    if (f == FocusState::Gameplay)
        SDL_SetRelativeMouseMode(SDL_TRUE);
    else
        SDL_SetRelativeMouseMode(SDL_FALSE);
}

bool InputManager::HandleFocusKeys(const SDL_Event& e) {
    if (e.type != SDL_KEYDOWN || e.key.repeat) return false;

    SDL_Keycode sym = e.key.keysym.sym;

    // Alt -> cycle focus (only when debug UI is visible)
    if ((sym == SDLK_LALT || sym == SDLK_RALT) && m_uiLayer && m_uiLayer->IsDebugVisible()) {
        SetFocus(m_focus == FocusState::Gameplay ? FocusState::UI : FocusState::Gameplay);
        return true;
    }

    // F3 -> toggle debug UI visibility + focus
    if (sym == SDLK_F3 && m_uiLayer) {
        m_uiLayer->ToggleDebugUI();
        if (m_uiLayer->IsDebugVisible())
            SetFocus(FocusState::UI);
        else
            SetFocus(FocusState::Gameplay);
        return true;
    }

    return false;
}

// --- Per-frame dispatch ---

void InputManager::PollAndDispatch() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {

        // 0. Always handle SDL_QUIT
        if (e.type == SDL_QUIT) {
            ActionEvent ae{Action::Quit, ActionState::Pressed};
            if (m_gameplayLayer) m_gameplayLayer->OnAction(ae);
            continue;
        }

        // 0.5 Handle window close (main window) even when viewports are active
        if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_CLOSE) {
            if (m_mainWindowId != 0 && e.window.windowID == m_mainWindowId) {
                ActionEvent ae{Action::Quit, ActionState::Pressed};
                if (m_gameplayLayer) m_gameplayLayer->OnAction(ae);
                continue;
            }

            if (m_uiLayer) m_uiLayer->OnRawEvent(e);
            continue;
        }

        // 1. Focus-toggle keys (Alt, F3) -- handled before anything else
        if (HandleFocusKeys(e)) continue;

        // 2. UI focus: everything goes to ImGui, nothing to gameplay
        if (m_focus == FocusState::UI) {
            if (m_uiLayer) m_uiLayer->OnRawEvent(e);

            // Click on empty area -> switch to gameplay
            if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
                if (m_uiLayer && !m_uiLayer->IsMouseOverUI()) {
                    SetFocus(FocusState::Gameplay);
                }
            }
            continue;   // UI has focus -- skip gameplay entirely
        }

        // 3. Gameplay focus: translate SDL -> ActionEvent, send to gameplay only
        //    (always update held-state so IsActionHeld stays correct)
        ActionEvent ae{};
        bool hasAction = false;

        switch (e.type) {
        case SDL_KEYDOWN: {
            if (e.key.repeat) break;
            auto it = m_keyToAction.find(e.key.keysym.sym);
            if (it != m_keyToAction.end()) {
                ae.action = it->second;
                ae.state = ActionState::Pressed;
                m_actionState[static_cast<size_t>(ae.action)] = true;
                hasAction = true;
            }
            break;
        }
        case SDL_KEYUP: {
            auto it = m_keyToAction.find(e.key.keysym.sym);
            if (it != m_keyToAction.end()) {
                ae.action = it->second;
                ae.state = ActionState::Released;
                m_actionState[static_cast<size_t>(ae.action)] = false;
                hasAction = true;
            }
            break;
        }
        case SDL_MOUSEBUTTONDOWN: {
            auto it = m_mouseToAction.find(e.button.button);
            if (it != m_mouseToAction.end()) {
                ae.action = it->second;
                ae.state = ActionState::Pressed;
                hasAction = true;
            }
            break;
        }
        case SDL_MOUSEBUTTONUP: {
            auto it = m_mouseToAction.find(e.button.button);
            if (it != m_mouseToAction.end()) {
                ae.action = it->second;
                ae.state = ActionState::Released;
                hasAction = true;
            }
            break;
        }
        case SDL_MOUSEMOTION: {
            ae.action = Action::LookDelta;
            ae.state = ActionState::Pressed;
            ae.x = static_cast<float>(e.motion.xrel);
            ae.y = static_cast<float>(e.motion.yrel);
            hasAction = true;
            break;
        }
        default:
            break;
        }

        if (hasAction && m_gameplayLayer) {
            m_gameplayLayer->OnAction(ae);
        }
    }
}

bool InputManager::IsActionHeld(Action action) const {
    return m_actionState[static_cast<size_t>(action)];
}
