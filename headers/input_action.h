#pragma once
#include <cstdint>

enum class Action : uint16_t {
    // Movement (continuous / held)
    MoveForward,
    MoveBackward,
    MoveLeft,
    MoveRight,
    Jump,
    Sneak,
    Sprint,

    // Camera
    LookDelta,

    // Block interaction
    BreakBlock,
    PlaceBlock,
    PlaceTree,

    // Toggles
    TogglePause,
    ToggleWireframe,
    ToggleAO,
    ToggleFullscreen,
    ToggleZoom,

    // Debug / cheat
    DebugBoostUp,
    DebugBoostForward,

    // System
    Quit,

    COUNT
};
