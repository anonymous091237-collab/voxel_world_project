#include "mesh.h"
#include <GL/glew.h>
#include "texture_loader.h"
#include <fstream>
#include <thread>
#include <mutex>
#include "chunk.h"




void UploadMeshToGPU(GLuint& VAO, GLuint& VBO, const std::vector<Vertex>& vertices) {

    if (VAO == 0) glGenVertexArrays(1, &VAO);
    if (VBO == 0) glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
    
    // Attribute 0: Position (vec4)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));

    // Attribute 1: UV (vec2)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));

    // Attribute 2: BlockType (float)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, blockType));

    // Attribute 3: Light (float)
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, light));

    glBindVertexArray(0);
}




float computeVertexAO(int side1, int side2, int corner) {
    if (side1 && side2) return 0.25f;
    return 1.0 - (side1 + side2 + corner) * 0.2f;
}




struct meshGenContext {

    Chunk *chunk;
    NeighborGrid *neighbors;
    FullBlock *fb;

    meshGenContext(Chunk &c,NeighborGrid &n, FullBlock &f) {
        chunk = &c;
        neighbors = &n;
        fb = &f;
    }
};



void AOMeshing(int startY, int endY, std::vector<Vertex>& waterMesh, std::vector<Vertex>& solidMesh,meshGenContext &mg) {

    const glm::vec3 ChunkPosition = {mg.chunk->cx*16,0,mg.chunk->cz*16};
    const glm::vec2 QUAD_UVS[4] = {
        {0.0f, 0.0f}, // Bottom-Left
        {1.0f, 0.0f}, // Bottom-Right
        {1.0f, 1.0f}, // Top-Right
        {0.0f, 1.0f}  // Top-Left
    };

    for (int y = startY; y < endY; y++) {
        for (int z = 0; z < CHUNK_DEPTH; z++) {
            for (int x = 0; x < CHUNK_WIDTH; x++) {

                uint8_t currentBlock = mg.chunk->blocks[x][y][z];
                if (currentBlock == AIR) continue;

                glm::vec3 basePos(x, y, z);

                for (int face = 0; face < 6; ++face) {
                    glm::vec3 neighborPos = basePos + mg.fb->FaceNormals[face];
                    uint8_t neighborBlock = mg.neighbors->getBlock(neighborPos);


                    bool isExposed;
                    if (currentBlock == WATER)
                        isExposed = neighborBlock == AIR;
                    else 
                        isExposed = neighborBlock == AIR || neighborBlock == WATER || neighborBlock == LEAVES ;
                    
                    if (!isExposed) continue;



                    // --- Compute AO for 4 vertices ---
                    float vAO[4];
                    for (int v = 0; v < 4; v++) {
                        bool s1 = mg.neighbors->isOpaque(basePos + mg.fb->AO_NEIGHBORS[face][v][0]);
                        bool s2 = mg.neighbors->isOpaque(basePos + mg.fb->AO_NEIGHBORS[face][v][1]);
                        bool c  = mg.neighbors->isOpaque(basePos + mg.fb->AO_NEIGHBORS[face][v][2]);

                        vAO[v] = computeVertexAO(s1,s2,c);
                    }


                    Vertex quad[4];
                    
                    for (int v = 0; v < 4; v++) {

                        glm::vec3 p = ChunkPosition+basePos +  mg.fb->FACE_VERTICES[face][v];
                        quad[v].position = glm::vec4(p, 1.0f);

                        quad[v].blockType = BLOCK_TYPES[currentBlock][face];
                        quad[v].light = mg.fb->DirectionalLight[face] * vAO[v];
                        quad[v].uv = QUAD_UVS[v];
                    }

                    auto& targetMesh = (currentBlock == WATER) ? waterMesh : solidMesh;

                    // Add two triangles (6 vertices)
                    int indices[6] = {0, 1, 2, 2, 3, 0};
                    for (int i = 0; i < 6; i++) {
                        targetMesh.push_back(quad[indices[i]]);
                    }
                }
            }
        }
    }
}





void Chunk::UpdateMeshWithAO(const std::unordered_map<uint64_t, Chunk>& worldChunks, const glm::vec3& renderPos, int numThreads) {


    FullBlock fb;
    TriangleCount = 0;
    NeighborGrid neighbors;

    // --- Populate neighbor chunks for AO and face exposure ---
    for (int dx = -1; dx <= 1; ++dx) {
        for (int dz = -1; dz <= 1; ++dz) {
            auto it = worldChunks.find(ChunkKey(cx + dx, cz + dz));
           neighbors.grid[dx + 1][dz + 1] = (it != worldChunks.end()) ? &it->second : nullptr;
        }
    }


    std::vector<std::vector<Vertex>> solidThreadBuffers(numThreads);
    std::vector<std::vector<Vertex>> waterThreadBuffers(numThreads);
    // Setup the Mesh Generation Context
    meshGenContext MGC(*this,neighbors,fb);



    // --- Threading ---
    std::vector<std::thread> threads;
    int slice = CHUNK_HEIGHT / numThreads;
    for (int t = 0; t < numThreads; ++t) {

        int y1 = (t == numThreads - 1) ? CHUNK_HEIGHT : (t + 1) * slice;

        threads.emplace_back(
            AOMeshing,                              // function pointer
            t * slice,
            y1,
            std::ref(waterThreadBuffers[t]),        // pass by reference
            std::ref(solidThreadBuffers[t]),        // pass by reference
            std::ref(MGC)                           // mg context by reference
        );
    }



    for (auto& th : threads) th.join();

    // --- Flatten buffers ---
    Solid.Mesh.clear();
    for (auto& b : solidThreadBuffers) Solid.Mesh.insert(Solid.Mesh.end(), b.begin(), b.end());
    Water.Mesh.clear();
    for (auto& b : waterThreadBuffers) Water.Mesh.insert(Water.Mesh.end(), b.begin(), b.end());

    Solid.vertexCount = Solid.Mesh.size();
    Water.vertexCount = Water.Mesh.size();
    TriangleCount = (Solid.vertexCount + Water.vertexCount) / 3;

    // --- Upload ---
    UploadMeshToGPU(Solid.VAO, Solid.VBO, Solid.Mesh);
    UploadMeshToGPU(Water.VAO, Water.VBO, Water.Mesh);
    dirty = false;
}












// Helper function to check if face is exposed
inline void CheckFaceExposed(int face, int& x, int& y, int& z) {
    switch(face) {
        case 0: z++; break; // Front
        case 1: z--; break; // Back
        case 2: x++; break; // Right
        case 3: x--; break; // Left
        case 4: y++; break; // Top
        case 5: y--; break; // Bottom
    }
}



uint8_t NeighborGrid::getBlock(int x, int y, int z) const {
    // vertical bounds
    if (y < 0 || y >= CHUNK_HEIGHT)
        return AIR;

    // figure out which chunk (dx, dz)
    int cx = 1;
    int cz = 1;

    int lx = x;
    int lz = z;

    if (x < 0)          { cx = 0; lx += CHUNK_WIDTH;  }
    else if (x >= CHUNK_WIDTH) { cx = 2; lx -= CHUNK_WIDTH; }

    if (z < 0)          { cz = 0; lz += CHUNK_DEPTH; }
    else if (z >= CHUNK_DEPTH) { cz = 2; lz -= CHUNK_DEPTH; }

    const Chunk* chunk = grid[cx][cz];
    if (!chunk) return AIR;

    return chunk->blocks[lx][y][lz];
}


bool NeighborGrid::isOpaque(glm::vec3 position) const {
    uint8_t b = getBlock(position);
    return (b != AIR && b != WATER);
}
