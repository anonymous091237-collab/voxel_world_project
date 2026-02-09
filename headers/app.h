#pragma once
#include <SDL2/SDL.h>
#include <world_gen.h>

#include <cstdint>
#include <memory>

#include "blockoutline.h"
#include "crosshair.h"
#include "debug_ui.h"
#include "physics.h"
#include "render_graph.h"
#include "shader.h"
// forward declarations
typedef unsigned int GLuint;

class App
{
  public:
    bool gameInit();
    bool runGame();
    void exitGame();

  private:
    bool CreateShaders();
    void BuildRenderGraph();
    void handleEvent();
    void DrawText(const std::string &text, glm::ivec2 position, const std::string &color, float scale = 1.0f);
    void UpdateChunkMeshes();
    void DrawWorldSolid();
    void DrawWorldWater();

    const int NBmotionblurframes = 4;

    int SCR_WIDTH = 1000;
    int SCR_HEIGHT = 800;
    SDL_Window *window;
    SDL_GLContext context;
    // current player position
    glm::vec3 *pos = nullptr;
    float TICK;
    // Constructors

    std::unique_ptr<Crosshair> crosshair;
    std::unique_ptr<BlockOutline> outline;
    std::unique_ptr<Player> player;

    std::unique_ptr<World> myWorld;
    GLuint wVAO = 0, wVBO = 0;
    GLuint TextureArray;
    GLuint TextureArrayLocation;
    glm::vec3 skyColor;
    uint8_t oakTree[5][7][5];

    // if set to false greedy meshing will be used aswell
    bool AmbientOcclusion = true;

    float deltaTime = 0;
    float accumulatedTime = 0;
    float lastFrame = 0;
    float Alastframe = 0;
    bool paused = false;
    bool isTextureVisible = false;
    bool quit = false;

    int meshUpdatesThisFrame = 0;

    SDL_Event e;

    GLuint taaShader;
    GLuint shaderProgram;
    GLuint outlineShader;
    GLuint textShader;
    GLuint crosshairShader;
    GLuint motionBlurShader;
    GLuint BlockTextures;
    GLuint textVAO;
    GLuint textVBO;
    GLuint atlasTex;
    GLuint sceneShader;

    RenderGraph renderGraph;
    DebugUI debugUI;
};
