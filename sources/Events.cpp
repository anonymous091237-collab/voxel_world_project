#include "app.h"




void App::handleEvent() {


    while (SDL_PollEvent(&e)) {
        debugUI.ProcessEvent(e);
        bool captureKeyboard = debugUI.WantsCaptureKeyboard();
        bool captureMouse = debugUI.WantsCaptureMouse();

        switch (e.type) {

            case SDL_QUIT:
                quit = true;
            break;
            case SDL_KEYDOWN:
                if (e.key.keysym.sym == SDLK_F3) {
                    debugUI.Toggle();
                    if (debugUI.IsVisible()) {
                        SDL_SetRelativeMouseMode(SDL_FALSE);
                    } else if (!paused) {
                        SDL_SetRelativeMouseMode(SDL_TRUE);
                    }
                    break;
                }

                if ((e.key.keysym.sym == SDLK_LALT || e.key.keysym.sym == SDLK_RALT) && debugUI.IsVisible()) {
                    SDL_SetRelativeMouseMode(SDL_FALSE);
                    break;
                }

                if (captureKeyboard)
                    break;

                switch (e.key.keysym.sym) {
                    case SDLK_ESCAPE:

                        paused = !paused;
                        if (!paused) SDL_SetRelativeMouseMode(SDL_TRUE);
                        else SDL_SetRelativeMouseMode(SDL_FALSE);


                    break;
                    case SDLK_b:

                        isTextureVisible = !isTextureVisible;
                    break;
                    case SDLK_t:

                        if (player->eyes.isFacingBlock)
                            myWorld->PlaceTree(
                                oakTree,
                                static_cast<int>(player->eyes.facingBlockPos.x),
                                static_cast<int>(player->eyes.facingBlockPos.y),
                                static_cast<int>(player->eyes.facingBlockPos.z)
                            );
                    break;
                    case SDLK_o:

                        AmbientOcclusion = !AmbientOcclusion;
                        for (auto& pair : myWorld->Chunks) {
                            Chunk& c = pair.second;
                            c.dirty = true;
                        }
                    break;
                    case SDLK_c:

                        if (player->eyes.FOV != 10) player->eyes.FOV = 10;
                        else player->eyes.FOV = 90;
                    break;
                    case SDLK_j:

                        player->velocity.y = 50;
                    break;
                    case SDLK_h:
                    player->velocity = glm::normalize(glm::vec3(player->eyes.Front.x, 0.0f, player->eyes.Front.z))*glm::vec3(50);
                    break;
                    case SDLK_F11:
                        Uint32 flags = SDL_GetWindowFlags(window);
                        bool isFullscreen = flags & SDL_WINDOW_FULLSCREEN_DESKTOP;
                        SDL_SetWindowFullscreen(window, isFullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
                        SDL_GetWindowSize(window, &SCR_WIDTH, &SCR_HEIGHT);

                        glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
                        

                    break;
                }
            break;
            case SDL_MOUSEMOTION:

                if (!paused && SDL_GetRelativeMouseMode())
                player->eyes.ProcessMouseMovement(e.motion.xrel, e.motion.yrel);
            break;

            case SDL_MOUSEBUTTONDOWN:
                if (debugUI.IsVisible() && e.button.button == SDL_BUTTON_LEFT) {
                    if (!SDL_GetRelativeMouseMode() && !debugUI.IsMouseOverUI()) {
                        SDL_SetRelativeMouseMode(SDL_TRUE);
                        break;
                    }
                    if (captureMouse)
                        break;
                }

                if (!paused && e.button.button == SDL_BUTTON_LEFT) {
                    if (player->eyes.isFacingBlock)
                    myWorld->BreakBlock(
                        static_cast<int>(player->eyes.facingBlockPos.x),
                        static_cast<int>(player->eyes.facingBlockPos.y),
                        static_cast<int>(player->eyes.facingBlockPos.z)
                    );
                }
            break;

        }
    }

}