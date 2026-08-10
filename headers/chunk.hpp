#pragma once

#include <GL/glew.h>
#include <mesh.h>
#include <texture_loader.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <string>
#include <unordered_map>

#include "noise.h"

// forward declaration
class World;

// Load a structure
class Structure {
   public:
    uint8_t* data;
    int width;
    int height;
    int depth;
    int size;
    Structure(const std::string& path, int width, int height, int depth);
    ~Structure();

    uint8_t& At(int x, int y, int z);
    [[nodiscard]] const uint8_t& At(int x, int y, int z) const;
};

void SetWorldSeed(uint64_t seed);

class Chunk {
   public:
    std::array<BlockID, (size_t)(CHUNK_WIDTH * CHUNK_DEPTH * CHUNK_HEIGHT)> blocks = {};

    Mesh Water;
    Mesh Solid;
    int TriangleCount = 0;


    ivecXZ pos;


    bool dirty = false;  // Has blocks changed since last save?

    bool data = false;  // Is blocks valid?

    Chunk() = default;
    Chunk(ivecXZ chunk_pos);
    ~Chunk();

    uint8_t CalculateHeight(
        PerlinNoise& perlin, int localX, int localZ, int& worldX, int& worldZ, bool& tree);
    void GenerateTerrain(World& world, const Structure& tree);

    void UpdateMeshWithAO(const std::unordered_map<uint64_t, Chunk>& worldChunks,
                          // const glm::vec3& renderPos,
                          int numThreads = 4);

    [[nodiscard]] BlockID At(int x, int y, int z) const;
    void Set(int x, int y, int z, BlockID src);

    [[nodiscard]] size_t GetIndex(int x, int y, int z) const;
    void DrawChunk();
    void DrawWater();
};
