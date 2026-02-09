#pragma once
#include "action_event.h"
#include <SDL2/SDL.h>

class InputLayer {
public:
    virtual ~InputLayer() = default;

    // Called for raw SDL events before action translation.
    // Return true to consume the event (stop propagation).
    virtual bool OnRawEvent(const SDL_Event& /*e*/) { return false; }

    // Called for translated game actions.
    // Return true to consume the action (stop propagation).
    virtual bool OnAction(const ActionEvent& /*ae*/) { return false; }
};
