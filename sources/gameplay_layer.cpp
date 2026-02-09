#include "gameplay_layer.h"
#include "app.h"

bool GameplayLayer::OnAction(const ActionEvent& ae) {
    if (ae.state == ActionState::Pressed) {
        switch (ae.action) {
        case Action::Quit:
            m_app.RequestQuit();
            return true;
        case Action::TogglePause:
            m_app.TogglePause();
            return true;
        case Action::BreakBlock:
            m_app.TryBreakBlock();
            return true;
        case Action::PlaceTree:
            m_app.TryPlaceTree();
            return true;
        case Action::ToggleWireframe:
            m_app.ToggleWireframe();
            return true;
        case Action::ToggleAO:
            m_app.ToggleAO();
            return true;
        case Action::ToggleZoom:
            m_app.ToggleZoom();
            return true;
        case Action::ToggleFullscreen:
            m_app.ToggleFullscreen();
            return true;
        case Action::DebugBoostUp:
            m_app.DebugBoostUp();
            return true;
        case Action::DebugBoostForward:
            m_app.DebugBoostForward();
            return true;
        default:
            break;
        }
    }

    // Camera look -- only dispatched when focus == Gameplay
    if (ae.action == Action::LookDelta) {
        m_app.ProcessMouseLook(ae.x, ae.y);
        return true;
    }

    return false;
}
