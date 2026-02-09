#pragma once
#include "input_action.h"
#include <cstdint>

enum class ActionState : uint8_t {
    Pressed,
    Released,
    Held
};

struct ActionEvent {
    Action      action;
    ActionState state;
    float x = 0.0f;
    float y = 0.0f;
};
