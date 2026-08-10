#define STB_IMAGE_IMPLEMENTATION
#include "texture_loader.h"

#include <iostream>

GLuint LoadTexture(const char* path, bool flip, int tileSize) {
    stbi_set_flip_vertically_on_load(flip);

    int width;
    int height;
    int channels;
    unsigned char* image_data = stbi_load(path, &width, &height, &channels, 0);
    if (image_data == nullptr) {
        std::cout << "Failed to load image: " << stbi_failure_reason() << '\n';
        return 0;
    }

    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    GLenum format = (channels == 4) ? GL_RGBA : GL_RGB;
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, image_data);

    // --- Set base/max mip levels BEFORE generating mipmaps ---
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);

    // Calculate max mip level so tiles never shrink below 1 pixel per tile
    int tilesX = width / tileSize;
    int tilesY = height / tileSize;
    int maxTiles = std::min(tilesX, tilesY);

    // Level where each tile is 1x1 pixel = log2(tile count)
    int maxLevel = (int)std::floor(std::log2(maxTiles));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, maxLevel);

    // Generate mipmaps up to maxLevel
    glGenerateMipmap(GL_TEXTURE_2D);

    // --- Texture filtering ---
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    GL_LINEAR_MIPMAP_LINEAR);  // trilinear
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,
                    GL_NEAREST);  // pixel perfect up close

    // --- Wrapping mode ---
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    // --- Anisotropic filtering ---
    GLfloat maxAnisotropy = 0.0f;
    glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAnisotropy);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, maxAnisotropy);

    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(image_data);

    return textureID;
}

glm::vec3 hexToVec3(std::string hex) {
    if (hex[0] == '#')
        hex = hex.substr(1);
    unsigned int rgb = std::stoul(hex, nullptr, 16);
    return glm::vec3(
        ((rgb >> 16) & 0xFF) / 255.0f, ((rgb >> 8) & 0xFF) / 255.0f, (rgb & 0xFF) / 255.0f);
}

int BLOCK_TYPES[9][6] = {
    // AIR
    {0, 0, 0, 0, 0, 0},

    // GRASS
    {grass_side, grass_side, grass_side, grass_side, grass_top, dirt},

    // DIRT
    {dirt, dirt, dirt, dirt, dirt, dirt},

    // STONE
    {stone, stone, stone, stone, stone, stone},

    // GRAVEL
    {gravel, gravel, gravel, gravel, gravel, gravel},

    // LEAVES
    {oak_leaves, oak_leaves, oak_leaves, oak_leaves, oak_leaves, oak_leaves},

    // LOG
    {oak_log_side, oak_log_side, oak_log_side, oak_log_side, oak_log_top, oak_log_top},

    // WATER
    {water, water, water, water, water, water},

    // SAND
    {sand, sand, sand, sand, sand, sand}};

// Text handeling

// Handle Text rendering
GlyphUV getGlyphUV(char c) {
    int index = (unsigned char)c;

    int col = index % CELLS_PER_ROW;
    int row = index / CELLS_PER_ROW;

    float u0 = (col * CELL_SIZE) / (float)ATLAS_SIZE;
    float u1 = u0 + (CELL_SIZE / (float)ATLAS_SIZE);

    float vTop = 1.0f - (row * CELL_SIZE) / (float)ATLAS_SIZE;
    float vBottom = 1.0f - ((row + 1) * CELL_SIZE) / (float)ATLAS_SIZE;

    return {u0, vTop, u1, vBottom};
}

void CreateTextVBO_VAO(GLuint& textVAO, GLuint& textVBO) {
    glGenVertexArrays(1, &textVAO);
    glGenBuffers(1, &textVBO);

    glBindVertexArray(textVAO);
    glBindBuffer(GL_ARRAY_BUFFER, textVBO);

    glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);  // position
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(TextVertex), (void*)0);

    glEnableVertexAttribArray(1);  // uv
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(TextVertex), (void*)(2 * sizeof(float)));

    glBindVertexArray(0);
}

void buildText(

    const std::string& text, float x, float y, float scale, std::vector<TextVertex>& out) {
    float cursorX = x;

    for (char c : text) {
        if (c == '\n') {
            y += CELL_SIZE * scale;
            cursorX = x;
            continue;
        }

        GlyphUV uv = getGlyphUV(c);
        float w = CELL_SIZE * scale;
        float h = CELL_SIZE * scale;

        out.push_back({cursorX, y, uv.u0, uv.v0});
        out.push_back({cursorX + w, y, uv.u1, uv.v0});
        out.push_back({cursorX + w, y + h, uv.u1, uv.v1});

        out.push_back({cursorX, y, uv.u0, uv.v0});
        out.push_back({cursorX + w, y + h, uv.u1, uv.v1});
        out.push_back({cursorX, y + h, uv.u0, uv.v1});
        cursorX += w;
    }
}

void GenTexArrays(GLuint& texArray) {
    std::vector<std::string> paths = {"data/assets/stone.png",
                                      "data/assets/dirt.png",
                                      "data/assets/grass_side.png",
                                      "data/assets/grass_top.png",
                                      "data/assets/water.png",
                                      "data/assets/gravel.png",
                                      "data/assets/oak_log_side.png",
                                      "data/assets/oak_log_top.png",
                                      "data/assets/oak_leaves.png",
                                      "data/assets/sand.png"};

    int width, height, channels;
    stbi_set_flip_vertically_on_load(true);

    unsigned char* firstData = stbi_load(paths[0].c_str(), &width, &height, &channels, 4);
    if (!firstData)
        return;

    int mipLevels = 1 + (int)std::floor(std::log2(std::max(width, height)));

    glGenTextures(1, &texArray);
    glBindTexture(GL_TEXTURE_2D_ARRAY, texArray);

    glTexStorage3D(GL_TEXTURE_2D_ARRAY, mipLevels, GL_RGBA8, width, height, (GLsizei)paths.size());

    for (int i = 0; i < (int)paths.size(); i++) {
        unsigned char* imageData = stbi_load(paths[i].c_str(), &width, &height, &channels, 4);
        if (imageData) {
            glTexSubImage3D(GL_TEXTURE_2D_ARRAY,
                            0,
                            0,
                            0,
                            i,
                            width,
                            height,
                            1,
                            GL_RGBA,
                            GL_UNSIGNED_BYTE,
                            imageData);
            stbi_image_free(imageData);
        }
    }

    stbi_image_free(firstData);

    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);

    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BASE_LEVEL, 0);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, mipLevels - 1);

    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_LOD_BIAS, 0.4f);

    if (glewIsSupported("GL_EXT_texture_filter_anisotropic")) {
        float maxAniso;
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);

        glTexParameterf(
            GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, std::min(1.0f, maxAniso));
    }
}

void DrawString(const std::string& text,
                float x,
                float y,
                float scale,
                const std::string& hexColor,
                GLuint textVAO,
                GLuint textVBO,
                GLuint fontTex,
                GLuint& shader,
                int windowWidth,
                int windowHeight) {
    std::vector<TextVertex> vertices;
    float cursorX = x;

    for (char c : text) {
        if (c == '\n') {
            y += 16 * scale;
            cursorX = x;
            continue;
        }

        GlyphUV uv = getGlyphUV(c);
        float w = CELL_SIZE * scale;
        float h = CELL_SIZE * scale;

        vertices.push_back({cursorX, y, uv.u0, uv.v0});
        vertices.push_back({cursorX + w, y, uv.u1, uv.v0});
        vertices.push_back({cursorX + w, y + h, uv.u1, uv.v1});

        vertices.push_back({cursorX, y, uv.u0, uv.v0});
        vertices.push_back({cursorX + w, y + h, uv.u1, uv.v1});
        vertices.push_back({cursorX, y + h, uv.u0, uv.v1});

        cursorX += 14 * scale;
    }

    if (vertices.empty())
        return;

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(shader);

    glUniform2f(
        glGetUniformLocation(shader, "screenSize"), (float)windowWidth, (float)windowHeight);
    glUniform3f(glGetUniformLocation(shader, "textColor"),
                hexToVec3(hexColor).r,
                hexToVec3(hexColor).g,
                hexToVec3(hexColor).b);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fontTex);

    glUniform1i(glGetUniformLocation(shader, "fontAtlas"), 0);

    glBindVertexArray(textVAO);
    glBindBuffer(GL_ARRAY_BUFFER, textVBO);
    glBufferData(
        GL_ARRAY_BUFFER, vertices.size() * sizeof(TextVertex), vertices.data(), GL_DYNAMIC_DRAW);

    glDrawArrays(GL_TRIANGLES, 0, vertices.size());

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glBindVertexArray(0);
}
