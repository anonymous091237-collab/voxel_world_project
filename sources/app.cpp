#include "app.h"

#include <GL/glew.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

#include "texture_loader.h"

bool App::Initialize() {
    std::cout << "Initializing Game...\n";
    configManager.Load();

    SCR_WIDTH = configManager.Window().width;
    SCR_HEIGHT = configManager.Window().height;
    AmbientOcclusion = configManager.Render().ambientOcclusion;
    oakTree = new Structure("data/tree.bin", 5, 7, 5);
    if (oakTree == nullptr) {
        std::cerr << "Failed to load tree!\n";
    }

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << '\n';
        return false;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    Uint32 windowFlags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE;
    if (configManager.Window().fullscreen) {
        windowFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    }

    window = SDL_CreateWindow("Dirt Cube SDL2 OpenGL",
                              SDL_WINDOWPOS_CENTERED,
                              SDL_WINDOWPOS_CENTERED,
                              SCR_WIDTH,
                              SCR_HEIGHT,
                              windowFlags);

    if (!window) {
        std::cerr << "Failed to create window " << SDL_GetError() << '\n';

        return false;
    }

    inputManager.SetMainWindowId(SDL_GetWindowID(window));

    context = SDL_GL_CreateContext(window);
    glewExperimental = GL_TRUE;

    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW\n";
        return false;
    }
    const GLubyte* version = glGetString(GL_VERSION);
    std::cout << "OpenGL version: " << version << '\n';

    std::cout << "SDL initialize\nOpenGl Initialized\n";

    int vsyncInterval = configManager.Window().vsync ? 1 : 0;
    if (SDL_GL_SetSwapInterval(vsyncInterval) != 0) {
        std::cerr << "Failed to set VSync: " << SDL_GetError() << '\n';
    }

    // Configure Global OpenGL State

    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);

    glDepthFunc(GL_LEQUAL);  // Try LEQUAL instead of LESS
    glDepthMask(GL_TRUE);

    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    glEnable(GL_BLEND);

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    if (!CreateShaders()) {
        return false;
    }
    std::cout << "Shaders created\n";

    // construct objects

    player = std::make_unique<Player>();
    player->eyes.FOV = configManager.Camera().fov;
    player->eyes.MouseSensitivity = configManager.Camera().mouseSensitivity;
    pos = &player->eyes.Position;
    TICK = player->TICK;

    int rd = configManager.Render().renderDistance;
    SetWorldSeed(configManager.World().seed);

    myWorld = std::make_unique<World>(rd, configManager.World().savePath);
    player->world_ptr = myWorld.get();
    crosshair = std::make_unique<Crosshair>(configManager.Render().crosshairSize);
    outline = std::make_unique<BlockOutline>();

    std::cout << "All objects constructed\n";

    glUniform3f(glGetUniformLocation(outlineShader, "outlineColor"), 0.0F, 0.0F, 0.0F);

    atlasTex = LoadTexture("data/assets/text_atlas.png");

    skyColor = configManager.Render().skyColor;
    glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
    glUseProgram(shaderProgram);

    // Fog uniforms
    glUniform3f(
        glGetUniformLocation(shaderProgram, "fogColor"), skyColor.r, skyColor.g, skyColor.b);
    glUniform1f(glGetUniformLocation(shaderProgram, "fogNear"), myWorld->RENDER_DIST * 16 - 40);
    glUniform1f(glGetUniformLocation(shaderProgram, "fogFar"), myWorld->RENDER_DIST * 16 - 8);

    glm::mat4 model = glm::mat4(1.0F);

    glUniformMatrix4fv(
        glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

    GenTexArrays(TextureArray);
    TextureArrayLocation = glGetUniformLocation(shaderProgram, "u_textureArray");

    // Bind the block texture array
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D_ARRAY, TextureArray);
    glUniform1i(TextureArrayLocation, 0);

    SDL_SetRelativeMouseMode(SDL_TRUE);
    lastFrame = SDL_GetTicks() * 0.001f;

    debugUI.Init(window, context);

    // --- Event system setup ---
    inputManager.Init();
    uiLayer = std::make_unique<UILayer>(debugUI);
    gameplayLayer = std::make_unique<GameplayLayer>(*this);
    inputManager.SetUILayer(uiLayer.get());
    inputManager.SetGameplayLayer(gameplayLayer.get());

    BuildRenderGraph();

    return true;
}

bool App::runGame() {
    std::cout << "Entering game loop\n";
    while (!quit) {
        float currentFrame = SDL_GetTicks() * 0.001f;
        deltaTime = currentFrame - lastFrame;

        lastFrame = currentFrame;

        if (deltaTime < 0.0F)
            deltaTime = 0.0F;

        // float fps = (deltaTime > 0.0F) ? (1.0F / deltaTime) : 0.0F;

        //----------
        // EVENTS
        //----------
        inputManager.PollAndDispatch();

        if (paused) {
            SDL_GetWindowSize(window, &SCR_WIDTH, &SCR_HEIGHT);
            glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
            continue;
        }

        accumulatedTime += deltaTime;
        // Apply physics each tick
        while (accumulatedTime >= TICK) {
            // Update player position based on input
            player->SetPosition(inputManager);
            myWorld->UpdateWorld(ivecXZ{.x = (int)pos->x, .z = (int)pos->z});
            accumulatedTime -= TICK;
        }

        // Smoothout the movement to match the individuals framerates
        float alpha = glm::clamp(accumulatedTime / TICK, 0.0F, 1.0F);
        *pos = glm::mix(player->PreviousTickPosition, player->CurrentTickPosition, alpha);

        // Update mesh data (chunk gen / remesh) before rendering
        UpdateChunkMeshes();

        player->eyes.BlockFacing(*myWorld);

        // Build per-frame context
        FrameContext fctx{};
        fctx.view = glm::lookAt(*pos, *pos + player->eyes.Front, player->eyes.Up);
        fctx.projection = glm::perspective(glm::radians(player->eyes.FOV),
                                           (float)SCR_WIDTH / (float)SCR_HEIGHT,
                                           0.2f,
                                           (float)myWorld->RENDER_DIST * 16);
        fctx.cameraPos = *pos;
        fctx.skyColor = skyColor;
        fctx.screenWidth = SCR_WIDTH;
        fctx.screenHeight = SCR_HEIGHT;
        fctx.deltaTime = deltaTime;

        player->eyes.UpdateFrustum(fctx.projection);

        renderGraph.Execute(fctx);

        SDL_GL_SwapWindow(window);
    }
    return true;
}

void App::BuildRenderGraph() {
    renderGraph.Clear();

    // --- 1. Clear ---
    renderGraph.AddPass(
        {.name = "Clear", .enabled = true, .state = {}, .execute = [](const FrameContext& ctx) {
             glClearColor(ctx.skyColor.r, ctx.skyColor.g, ctx.skyColor.b, 1.0F);
             glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
         }});

    // --- 2. Opaque world (solid chunks) ---
    {
        PassState s;
        s.depthTest = true;
        s.depthWrite = true;
        s.blend = false;
        s.cullFace = true;

        renderGraph.AddPass(
            {.name = "Opaque World",
             .enabled = true,
             .state = s,
             .execute = [this](const FrameContext& ctx) {
                 glPolygonMode(GL_FRONT_AND_BACK, isTextureVisible ? GL_LINE : GL_FILL);
                 glUseProgram(shaderProgram);
                 glUniformMatrix4fv(
                     glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, &ctx.view[0][0]);
                 glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"),
                                    1,
                                    GL_FALSE,
                                    &ctx.projection[0][0]);
                 glUniform3fv(
                     glGetUniformLocation(shaderProgram, "uCameraPos"), 1, &ctx.cameraPos[0]);

                 glActiveTexture(GL_TEXTURE0);
                 glBindTexture(GL_TEXTURE_2D_ARRAY, TextureArray);

                 DrawWorldSolid();
             }});
    }

    // --- 3. Transparent world (water) ---
    {
        PassState s;
        s.depthTest = true;
        s.depthWrite = false;
        s.blend = true;
        s.blendSrc = GL_SRC_ALPHA;
        s.blendDst = GL_ONE_MINUS_SRC_ALPHA;
        s.cullFace = true;

        renderGraph.AddPass({.name = "Water",
                             .enabled = true,
                             .state = s,
                             .execute = [this](const FrameContext& ctx) {
                                 glPolygonMode(GL_FRONT_AND_BACK,
                                               isTextureVisible ? GL_LINE : GL_FILL);
                                 DrawWorldWater();
                             }});
    }

    // --- 4. Block outline ---
    {
        PassState s;
        s.depthTest = true;
        s.depthWrite = true;
        s.blend = false;
        s.cullFace = false;
        s.lineWidth = 2.0F;

        renderGraph.AddPass(
            {"Block Outline", true, s, [this](const FrameContext& ctx) {
                 if (!player->eyes.isFacingBlock)
                     return;
                 outline->Draw(
                     outlineShader, player->eyes.facingBlockPos, ctx.view, ctx.projection);
             }});
    }

    // --- 5. Crosshair (screen-space overlay) ---
    {
        PassState s;
        s.depthTest = false;
        s.depthWrite = false;
        s.blend = true;
        s.blendSrc = GL_ONE_MINUS_DST_COLOR;
        s.blendDst = GL_ZERO;
        s.cullFace = false;

        renderGraph.AddPass({"Crosshair", true, s, [this](const FrameContext& ctx) {
                                 crosshair->Draw(
                                     crosshairShader, ctx.screenWidth, ctx.screenHeight);
                             }});
    }

    // --- 6. Debug UI (ImGui) ---
    {
        PassState s;
        s.depthTest = false;
        s.depthWrite = false;
        s.blend = true;
        s.cullFace = false;

        renderGraph.AddPass({.name = "Debug UI",
                             .enabled = true,
                             .state = s,
                             .execute = [this](const FrameContext& ctx) {
                                 debugUI.BeginFrame();

                                 DebugStats stats{};
                                 // Performance
                                 stats.fps = (ctx.deltaTime > 0.0F) ? (1.0F / ctx.deltaTime) : 0.0F;
                                 stats.frameTimeMs = ctx.deltaTime * 1000.0F;
                                 stats.deltaTime = ctx.deltaTime;
                                 // Player / Camera
                                 stats.posX = pos->x;
                                 stats.posY = pos->y;
                                 stats.posZ = pos->z;
                                 stats.yaw = player->eyes.Yaw;
                                 stats.pitch = player->eyes.Pitch;
                                 stats.fov = player->eyes.FOV;
                                 stats.velX = player->velocity.x;
                                 stats.velY = player->velocity.y;
                                 stats.velZ = player->velocity.z;
                                 stats.onGround = player->onGround;
                                 // World
                                 stats.renderDistance = myWorld->RENDER_DIST;
                                 stats.loadedChunks = static_cast<int>(myWorld->Chunks.size());
                                 stats.dirtyChunks = 0;
                                 for (auto& [k, c] : myWorld->Chunks)
                                     if (c.dirty)
                                         stats.dirtyChunks++;
                                 stats.meshUpdatesThisFrame = meshUpdatesThisFrame;
                                 // Physics
                                 stats.bodyCollision = player->bodyCollision;
                                 stats.headCollision = player->HeadCollision;
                                 stats.feetCollision = player->FeetCollision;
                                 stats.inWater = player->inWAter;
                                 // Rendering
                                 stats.wireframe = isTextureVisible;
                                 stats.ambientOcclusion = AmbientOcclusion;

                                 debugUI.Render(stats, configManager);

                                 if (player->eyes.FOV != configManager.Camera().zoomFov) {
                                     player->eyes.FOV = configManager.Camera().fov;
                                 }
                                 player->eyes.MouseSensitivity =
                                     configManager.Camera().mouseSensitivity;
                                 skyColor = configManager.Render().skyColor;

                                 if (configManager.Render().ambientOcclusion != AmbientOcclusion) {
                                     AmbientOcclusion = configManager.Render().ambientOcclusion;
                                     for (auto& pair : myWorld->Chunks) {
                                         pair.second.dirty = true;
                                     }
                                 }

                                 if (stats.wireframe != isTextureVisible) {
                                     isTextureVisible = stats.wireframe;
                                 }
                             }});
    }
}

bool App::CreateShaders() {
    shaderProgram =
        loadShaderProgram("data/shaders/mainVertex.glsl", "data/shaders/mainFragment.glsl");
    if (shaderProgram == GL_FALSE) {
        return false;
    }

    outlineShader =
        loadShaderProgram("data/shaders/outlineVert.glsl", "data/shaders/outlineFrag.glsl");
    if (outlineShader == GL_FALSE) {
        return false;
    }

    textShader = loadShaderProgram("data/shaders/TextVS.glsl", "data/shaders/TextFS.glsl");
    if (textShader == GL_FALSE) {
        return false;
    }

    crosshairShader =
        loadShaderProgram("data/shaders/crosshairvs.glsl", "data/shaders/crosshairfs.glsl");
    return crosshairShader != GL_FALSE;
}

void App::exitGame() {
    pos = nullptr;
    debugUI.Shutdown();
    SDL_Quit();
}