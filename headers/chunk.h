#pragma once

#include <GL/glew.h>
#include <vector>
#include <unordered_map>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <string>
#include <sstream>
#include <mesh.h>
#include <texture_loader.h>
const int CHUNK_WIDTH = 16;
const int CHUNK_DEPTH = 16;
const int CHUNK_HEIGHT = 256;





// Load a structure
bool LoadStruct(const std::string &path, uint8_t *data, int X, int Y, int Z);


void ChunkPos(float x, float z, int& cx, int& cz);
void LocalPos(float x, float z, int& lx, int& lz);
void NotChunkKey(uint64_t key, int32_t& x, int32_t& z);
uint64_t ChunkKey(int32_t x, int32_t z);








class Chunk {
public:
    uint8_t blocks[CHUNK_WIDTH][CHUNK_HEIGHT][CHUNK_DEPTH] = {};

    Mesh Water;
    Mesh Solid;
    int TriangleCount = 0;
    int currentLOD = 1;  // store the current mesh LOD
    int cx, cz;
    bool needsrecacl = false;
    int index;

    bool active = false;
    bool dirty = false; 
    bool data = true;


    glm::vec3 chunkOffset;
    Chunk() = default;
    Chunk(int a, int b);
    ~Chunk();

    void GenerateChunkData(std::unordered_map<uint64_t, Chunk>& Chunks, const uint8_t tree[5][7][5]);

    // --- Updated mesh functions now take renderPos for chunk-relative vertices ---
    void UpdateMeshWithAO(const std::unordered_map<uint64_t, Chunk>& worldChunks,const glm::vec3& renderPos,int numThreads = 4);

    //void UpdateMeshNoAO(const std::unordered_map<uint64_t, Chunk>& worldChunks,const glm::vec3& renderPos, int numThreads = 4);

    void DrawChunk();
    void DrawWater();
      
   
};
int ComputeLOD(const glm::vec3& cameraPos ,int cx,int cz);