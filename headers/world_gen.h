
#pragma once

#include <GL/glew.h>

#include <cstdint>
#include <fstream>

#include "chunk.hpp"

struct ChunkHeader {
    uint8_t terrainGenerated;  // was GenerateTerrain called
    uint8_t padding[7];        // keep the block data aligned to 8 bytes
};

class World {
   public:
    int RENDER_DIST;
    ivecXZ CurrentChunkPos = {.x = 0, .z = 0};
    std::string path;
    std::fstream file;


    // should only contain chunks currently loaded in RAM
    std::unordered_map<uint64_t, Chunk> Chunks;

    // should contain every chunk that has been saved to disk
    std::unordered_map<uint64_t, uint64_t> ChunksIndex;

    //=========================================
    World(int render_dist, std::string path);
    ~World();
    //=========================================


    void BreakBlock(int x, int y, int z);
    void PlaceTree(const Structure& tree, int worldX, int worldY, int worldZ);


    void notifyNeighbors(ivecXZ chunk_pos);


    void DrawChunks();
    void UpdateWorld(ivecXZ pos);

    void CreateChunk(ivecXZ chunk_pos);

   private:
    void LoadWorld();
    void SaveWorld();

    void LoadChunk(ivecXZ chunk_pos);
    void SaveChunk(ivecXZ chunk_pos);
};
