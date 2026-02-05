
#pragma once 

#include <vector>
#include <GL/glew.h>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>

#include "chunk.h"


class Chunk;



void ChunkPos(float x, float z, int& cx, int& cz);
void LocalPos(float x, float z, int& lx, int& lz);
uint64_t ChunkKey(int32_t x, int32_t z);
void NotChunkKey(uint64_t key, int32_t& x, int32_t& z);







class World {
   public:
    int RENDER_DIST;
    int CurrentChunkX = 0;
    int CurrentChunkZ = 0;


    bool dirty = false;

    // the path of the file
    std::string WorldFilePath; 
    // the file containing the world  
    std::fstream file;
    // WorldFilePath/world.dat
    std::unordered_map<uint64_t, Chunk> Chunks;
    // WorldFilePath/world.idx
    std::unordered_map<uint64_t,uint64_t> ChunksIndex;



    std::vector<uint64_t> chunksToBeLoaded;
    std::vector<uint64_t> chunksToBeSaved;
    void notifyNeighbors(int cx,int cz);

    void LoadChunk(int cx,int cz);
    void SaveChunk(int cx, int cz);
    void UpdateWorld();


    std::unordered_map<uint64_t, Mesh> SuperChunksSolid;
    std::unordered_map<uint64_t, Mesh> SuperChunksWater;

    void UpdateSuperChunkMesh(int cx,int cz);

    void DrawChunks();

    //void GenerateWorld();
    void ReadIndexFile();
    World(int a, const std::string &path);
    
    void PlaceTree(const uint8_t tree[5][7][5], int worldX, int worldY,int worldZ);

    void CheckCurrentChunk(float x,float z);  // only use this to updte all the chunks
    void BreakBlock(int x, int y, int z);
    ~World();
};

//uint8_t getBlockAt(World& world,glm::vec3 blockPos);