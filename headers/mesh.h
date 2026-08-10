#pragma once
#include <glm/glm.hpp>

#include "common.hpp"

using GLuint = unsigned int;

class Chunk;

// VERTEX
struct Vertex {
    glm::vec4 position;
    glm::vec2 uv;
    float blockType;
    float light;
};

struct Mesh {
    GLuint VBO = 0;
    GLuint VAO = 0;
    std::vector<Vertex> Mesh;
    uint32_t vertexCount = 0;
};

struct FullBlock {
    const std::array<float, 6> DirectionalLight = {0.75, 0.75, 0.85, 0.85, 1, 0.5};

    // Corrected Face Vertices (CCW winding)
    const glm::vec3 FACE_VERTICES[6][4] = {
        {{0, 0, 1}, {1, 0, 1}, {1, 1, 1}, {0, 1, 1}},  // Front (+Z)
        {{1, 0, 0}, {0, 0, 0}, {0, 1, 0}, {1, 1, 0}},  // Back (-Z)
        {{1, 0, 1}, {1, 0, 0}, {1, 1, 0}, {1, 1, 1}},  // Right (+X)
        {{0, 0, 0}, {0, 0, 1}, {0, 1, 1}, {0, 1, 0}},  // Left (-X)
        {{0, 1, 1}, {1, 1, 1}, {1, 1, 0}, {0, 1, 0}},  // Top (+Y)
        {{0, 0, 0}, {1, 0, 0}, {1, 0, 1}, {0, 0, 1}}   // Bottom (-Y)
    };

    const glm::vec3 FaceNormals[6] = {
        {0, 0, 1}, {0, 0, -1}, {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}};
    const glm::vec2 UVs[4] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};

    // AO_NEIGHBORS[face][vertex][3] -> { side1, side2, corner }
    // side1 and side2 are the two adjacent neighbors, corner is the diagonal.

    const glm::vec3 AO_NEIGHBORS[6][4][3] = {
        // Front (+Z)  FACE_VERTICES: 0=BL, 1=BR, 2=TR, 3=TL
        {
            {{-1, 0, 1}, {0, -1, 1}, {-1, -1, 1}},  // BL
            {{1, 0, 1}, {0, -1, 1}, {1, -1, 1}},    // BR
            {{1, 0, 1}, {0, 1, 1}, {1, 1, 1}},      // TR
            {{-1, 0, 1}, {0, 1, 1}, {-1, 1, 1}}     // TL
        },

        // Back (-Z)  FACE_VERTICES: 0=BR, 1=BL, 2=TL, 3=TR
        {
            {{1, 0, -1}, {0, -1, -1}, {1, -1, -1}},    // (v0)
            {{-1, 0, -1}, {0, -1, -1}, {-1, -1, -1}},  // (v1)
            {{-1, 0, -1}, {0, 1, -1}, {-1, 1, -1}},    // (v2)
            {{1, 0, -1}, {0, 1, -1}, {1, 1, -1}}       // (v3)
        },

        // Right (+X)  FACE_VERTICES: 0=BL, 1=BR, 2=TR, 3=TL
        {
            {{1, 0, 1}, {1, -1, 0}, {1, -1, 1}},    // BL
            {{1, 0, -1}, {1, -1, 0}, {1, -1, -1}},  // BR
            {{1, 0, -1}, {1, 1, 0}, {1, 1, -1}},    // TR
            {{1, 0, 1}, {1, 1, 0}, {1, 1, 1}}       // TL
        },

        // Left (-X)  FACE_VERTICES: 0=BL, 1=BR, 2=TR, 3=TL
        {
            {{-1, 0, -1}, {-1, -1, 0}, {-1, -1, -1}},  // BL
            {{-1, 0, 1}, {-1, -1, 0}, {-1, -1, 1}},    // BR
            {{-1, 0, 1}, {-1, 1, 0}, {-1, 1, 1}},      // TR
            {{-1, 0, -1}, {-1, 1, 0}, {-1, 1, -1}}     // TL
        },

        // Top (+Y)  FACE_VERTICES: 0=BL, 1=BR, 2=TR, 3=TL
        {
            {{-1, 1, 0}, {0, 1, 1}, {-1, 1, 1}},   // BL
            {{1, 1, 0}, {0, 1, 1}, {1, 1, 1}},     // BR
            {{1, 1, 0}, {0, 1, -1}, {1, 1, -1}},   // TR
            {{-1, 1, 0}, {0, 1, -1}, {-1, 1, -1}}  // TL
        },

        // Bottom (-Y)  FACE_VERTICES: 0=BL, 1=BR, 2=TR, 3=TL
        {
            {{-1, -1, 0}, {0, -1, -1}, {-1, -1, -1}},  // BL
            {{1, -1, 0}, {0, -1, -1}, {1, -1, -1}},    // BR
            {{1, -1, 0}, {0, -1, 1}, {1, -1, 1}},      // TR
            {{-1, -1, 0}, {0, -1, 1}, {-1, -1, 1}}     // TL
        }};
};

void UploadMeshToGPU(GLuint& VAO, GLuint& VBO, const std::vector<Vertex>& vertices);

struct NeighborGrid {
    static constexpr int PAD = 1;
    static constexpr int W = CHUNK_WIDTH + PAD * 2;
    static constexpr int D = CHUNK_DEPTH + PAD * 2;

    BlockID ChunkGrid[W][CHUNK_HEIGHT][D];
    NeighborGrid(const std::unordered_map<uint64_t, Chunk>& Chunks, int cx, int cz);

    inline BlockID getBlock(int x, int y, int z) const {
        return ChunkGrid[x + 1][y][z + 1];
    }

    inline BlockID getBlock(glm::vec3 pos) const {
        return getBlock(pos.x, pos.y, pos.z);
    }

    /*inline bool isOpaque(glm::vec3 pos) const {
        return getBlock(pos) != AIR || getBlock(pos) != WATER ;
    }
    inline bool isOpaque(int x, int y, int z) const {
        return getBlock(x,y,z) != AIR || getBlock(x,y,z) != WATER ;
    }*/
};
