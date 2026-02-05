#pragma once
#include <glm/glm.hpp>

typedef unsigned int GLuint;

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
    const float DirectionalLight[6] = {0.75f, 0.75f, 0.85f, 0.85f, 1.0f, 0.5f};

    // Corrected Face Vertices (CCW winding)
    const glm::vec3 FACE_VERTICES[6][4] = {
        {{0,0,1},{1,0,1},{1,1,1},{0,1,1}}, // Front (+Z)
        {{1,0,0},{0,0,0},{0,1,0},{1,1,0}}, // Back (-Z)
        {{1,0,1},{1,0,0},{1,1,0},{1,1,1}}, // Right (+X)
        {{0,0,0},{0,0,1},{0,1,1},{0,1,0}}, // Left (-X)
        {{0,1,1},{1,1,1},{1,1,0},{0,1,0}}, // Top (+Y)
        {{0,0,0},{1,0,0},{1,0,1},{0,0,1}}  // Bottom (-Y)
    };

    const glm::vec3 FaceNormals[6] = {
        {0,0,1}, {0,0,-1}, {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}
    };
    const glm::vec2 UVs[4] = {{0,0}, {1,0}, {1,1}, {0,1}};

    // AO_NEIGHBORS[face][vertex][3] -> { side1, side2, corner }
    // side1 and side2 are the two adjacent neighbors, corner is the diagonal.
    
    const glm::vec3 AO_NEIGHBORS[6][4][3] = {
        // Front (+Z)  FACE_VERTICES: 0=BL, 1=BR, 2=TR, 3=TL
        {
            {{-1, 0, 1}, { 0,-1, 1}, {-1,-1, 1}}, // BL
            {{ 1, 0, 1}, { 0,-1, 1}, { 1,-1, 1}}, // BR
            {{ 1, 0, 1}, { 0, 1, 1}, { 1, 1, 1}}, // TR
            {{-1, 0, 1}, { 0, 1, 1}, {-1, 1, 1}}  // TL
        },

        // Back (-Z)  FACE_VERTICES: 0=BR, 1=BL, 2=TL, 3=TR
        {
            {{ 1, 0,-1}, { 0,-1,-1}, { 1,-1,-1}}, // (v0)
            {{-1, 0,-1}, { 0,-1,-1}, {-1,-1,-1}}, // (v1)
            {{-1, 0,-1}, { 0, 1,-1}, {-1, 1,-1}}, // (v2)
            {{ 1, 0,-1}, { 0, 1,-1}, { 1, 1,-1}}  // (v3)
        },

        // Right (+X)  FACE_VERTICES: 0=BL, 1=BR, 2=TR, 3=TL
        {
            {{ 1, 0, 1}, { 1,-1, 0}, { 1,-1, 1}}, // BL
            {{ 1, 0,-1}, { 1,-1, 0}, { 1,-1,-1}}, // BR
            {{ 1, 0,-1}, { 1, 1, 0}, { 1, 1,-1}}, // TR
            {{ 1, 0, 1}, { 1, 1, 0}, { 1, 1, 1}}  // TL
        },

        // Left (-X)  FACE_VERTICES: 0=BL, 1=BR, 2=TR, 3=TL
        {
            {{-1, 0,-1}, {-1,-1, 0}, {-1,-1,-1}}, // BL
            {{-1, 0, 1}, {-1,-1, 0}, {-1,-1, 1}}, // BR
            {{-1, 0, 1}, {-1, 1, 0}, {-1, 1, 1}}, // TR
            {{-1, 0,-1}, {-1, 1, 0}, {-1, 1,-1}}  // TL
        },

        // Top (+Y)  FACE_VERTICES: 0=BL, 1=BR, 2=TR, 3=TL
        {
            {{-1, 1, 0}, { 0, 1, 1}, {-1, 1, 1}}, // BL
            {{ 1, 1, 0}, { 0, 1, 1}, { 1, 1, 1}}, // BR
            {{ 1, 1, 0}, { 0, 1,-1}, { 1, 1,-1}}, // TR
            {{-1, 1, 0}, { 0, 1,-1}, {-1, 1,-1}}  // TL
        },

        // Bottom (-Y)  FACE_VERTICES: 0=BL, 1=BR, 2=TR, 3=TL
        {
            {{-1,-1, 0}, { 0,-1,-1}, {-1,-1,-1}}, // BL
            {{ 1,-1, 0}, { 0,-1,-1}, { 1,-1,-1}}, // BR
            {{ 1,-1, 0}, { 0,-1, 1}, { 1,-1, 1}}, // TR
            {{-1,-1, 0}, { 0,-1, 1}, {-1,-1, 1}}  // TL
        }
    };
};


struct NeighborGrid {
    const Chunk* grid[3][3]; // 3x3 grid of chunks (Center is 1,1)

    
    uint8_t getBlock(int x, int y, int z) const;
    uint8_t getBlock(glm::vec3 position) const {
        return getBlock(
            static_cast<int>(position.x),
            static_cast<int>(position.y),
            static_cast<int>(position.z)
        );
    }

    bool isOpaque(glm::vec3 position) const;

};

void UploadMeshToGPU(GLuint& VAO, GLuint& VBO, const std::vector<Vertex>& vertices);





