#pragma once

#include <GL/glew.h>

#include <glm/glm.hpp>
#include <string>
#include <vector>

#include "stb_image.h"

GLuint LoadTexture(const char* path, bool flip = true, int tileSize = 16);
glm::vec3 hexToVec3(std::string hex);

// The texture id lowercase and block id upper case
enum TextureID : uint8_t {
    stone,
    dirt,
    grass_side,
    grass_top,
    water,
    gravel,
    oak_log_side,
    oak_log_top,
    oak_leaves,
    oak_planks,
    sand
};

struct BlockType {
    unsigned int front;
    unsigned int back;
    unsigned int left;
    unsigned int right;
    unsigned int top;
    unsigned int bottom;
};

extern int BLOCK_TYPES[9][6];

void GenTexArrays(GLuint& texArray);

// TEXT Rendering
constexpr int ATLAS_SIZE = 512;
constexpr int CELL_SIZE = 32;
constexpr int CELLS_PER_ROW = 16;

struct GlyphUV {
    float u0, v0;
    float u1, v1;
};

GlyphUV getGlyphUV(char c);

struct TextVertex {
    float x, y;  // screen space (pixels or NDC)
    float u, v;  // atlas UV
};

// GLuint loadAtlastexture();

void CreateTextVBO_VAO(GLuint& textVAO, GLuint& textVBO);

void buildText(

    const std::string& text, float x, float y, float scale, std::vector<TextVertex>& out);

void DrawString(const std::string& text,
                float x,
                float y,
                float scale,
                const std::string& hexColor,  // New Hex Parameter
                GLuint textVAO,
                GLuint textVBO,
                GLuint fontTex,
                GLuint& shader,
                int windowWidth,
                int windowHeight);
