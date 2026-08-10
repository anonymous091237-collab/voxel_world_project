#include <GL/glew.h>

#include "app.h"


// --- Action method implementations for App ---

void App::TogglePause() {
    paused = !paused;
    // Focus change handles cursor capture
    if (paused)
        inputManager.SetFocus(FocusState::UI);
    else
        inputManager.SetFocus(FocusState::Gameplay);
}

void App::TryBreakBlock() {
    if (!paused && player->eyes.isFacingBlock) {
        myWorld->BreakBlock(static_cast<int>(player->eyes.facingBlockPos.x),
                            static_cast<int>(player->eyes.facingBlockPos.y),
                            static_cast<int>(player->eyes.facingBlockPos.z));
    }
}

void App::TryPlaceTree() {
    if (player->eyes.isFacingBlock) {
        myWorld->PlaceTree(*oakTree,
                           static_cast<int>(player->eyes.facingBlockPos.x),
                           static_cast<int>(player->eyes.facingBlockPos.y),
                           static_cast<int>(player->eyes.facingBlockPos.z));
    }
}

void App::ToggleAO() {
    AmbientOcclusion = !AmbientOcclusion;
    for (auto& pair : myWorld->Chunks) {
        Chunk& c = pair.second;
        c.dirty = true;
    }
}

void App::ToggleZoom() {
    float zoomFov = configManager.Camera().zoomFov;
    float baseFov = configManager.Camera().fov;
    if (player->eyes.FOV != zoomFov)
        player->eyes.FOV = zoomFov;
    else
        player->eyes.FOV = baseFov;
}

void App::ToggleFullscreen() {
    Uint32 flags = SDL_GetWindowFlags(window);
    bool isFullscreen = flags & SDL_WINDOW_FULLSCREEN_DESKTOP;
    SDL_SetWindowFullscreen(window, isFullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
    SDL_GetWindowSize(window, &SCR_WIDTH, &SCR_HEIGHT);
    glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
}

void App::DebugBoostUp() {
    player->velocity.y = 50;
}

void App::DebugBoostForward() {
    player->velocity =
        glm::normalize(glm::vec3(player->eyes.Front.x, 0.0f, player->eyes.Front.z)) * glm::vec3(50);
}

void App::ProcessMouseLook(float xrel, float yrel) {
    if (!paused)
        player->eyes.ProcessMouseMovement(xrel, yrel);
}