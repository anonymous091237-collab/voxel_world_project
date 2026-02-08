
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

        glm::vec2 CurrentChunkPos={0,0};

        std::string FolderPath; 
        std::fstream file;
        std::unordered_map<uint64_t, Chunk> Chunks;
        std::unordered_map<uint64_t,uint64_t> ChunksIndex;
        World(int a, const std::string &path);
        ~World();



        void BreakBlock(int x, int y, int z);
        void PlaceTree(const uint8_t tree[5][7][5], int worldX, int worldY,int worldZ);

        void notifyNeighbors(int cx,int cz);
        void DrawChunks();
        void UpdateWorld(glm::vec2 pos);

        void CreateChunk(int cx, int cz);
    private:


        void LoadWorld();
        void SaveWorld();

        
        void LoadChunk(int cx,int cz);
        void SaveChunk(int cx, int cz);


};
