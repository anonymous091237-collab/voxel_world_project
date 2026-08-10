#include "mesh.h"

#include <GL/glew.h>

#include "common.hpp"
#include "texture_loader.h"

// #include <fstream>
#include <thread>
// #include <mutex>
#include "chunk.hpp"

void UploadMeshToGPU(GLuint& VAO, GLuint& VBO, const std::vector<Vertex>& vertices) {
    if (VAO == 0)
        glGenVertexArrays(1, &VAO);
    if (VBO == 0)
        glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    const auto bufferSize = static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex));
    glBufferData(GL_ARRAY_BUFFER, bufferSize, vertices.data(), GL_STATIC_DRAW);

    // Attribute 0: Position (vec4)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));

    // Attribute 1: UV (vec2)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));

    // Attribute 2: BlockType (float)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(
        2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, blockType));

    // Attribute 3: Light (float)
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, light));

    glBindVertexArray(0);
}

float computeVertexAO(int side1, int side2, int corner) {
    if (side1 && side2)
        return 0.25f;
    return 1.0 - (side1 + side2 + corner) * 0.2f;
}

struct meshGenContext {
    Chunk* chunk;
    NeighborGrid* neighbors;
    FullBlock* fb;

    meshGenContext(Chunk& c, NeighborGrid& n, FullBlock& f) {
        chunk = &c;
        neighbors = &n;
        fb = &f;
    }
};

void AOMeshing(int startY,
               int endY,
               std::vector<Vertex>& waterMesh,
               std::vector<Vertex>& solidMesh,
               meshGenContext& mg) {
    const glm::vec3 ChunkPosition = {
        mg.chunk->pos.x * CHUNK_WIDTH, 0, mg.chunk->pos.z * CHUNK_DEPTH};

    const glm::vec2 QUAD_UVS[4] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};

    auto& G = mg.neighbors->ChunkGrid;

    for (int y = startY; y < endY; y++) {
        for (int z = 1; z <= CHUNK_DEPTH; z++) {
            for (int x = 1; x <= CHUNK_WIDTH; x++) {
                const auto currentBlock = G[x][y][z];
                if (currentBlock == BlockID::AIR) {
                    continue;
                }

                for (int face = 0; face < 6; ++face) {
                    const glm::ivec3 n = mg.fb->FaceNormals[face];
                    auto neighborBlock = G[x + n.x][y + n.y][z + n.z];

                    bool isExposed =
                        (currentBlock == BlockID::WATER)
                            ? (neighborBlock == BlockID::AIR)

                            : (neighborBlock == BlockID::AIR || neighborBlock == BlockID::WATER ||
                               neighborBlock == BlockID::LEAVES);

                    if (!isExposed)
                        continue;

                    float vAO[4];

                    for (int v = 0; v < 4; v++) {
                        const glm::ivec3& o1 = mg.fb->AO_NEIGHBORS[face][v][0];
                        const glm::ivec3& o2 = mg.fb->AO_NEIGHBORS[face][v][1];
                        const glm::ivec3& oc = mg.fb->AO_NEIGHBORS[face][v][2];

                        bool s1 = G[x + o1.x][y + o1.y][z + o1.z] != BlockID::AIR;
                        bool s2 = G[x + o2.x][y + o2.y][z + o2.z] != BlockID::AIR;
                        bool c = G[x + oc.x][y + oc.y][z + oc.z] != BlockID::AIR;

                        vAO[v] = computeVertexAO(s1, s2, c);
                    }

                    Vertex quad[4];

                    for (int v = 0; v < 4; v++) {
                        const glm::vec3& off = mg.fb->FACE_VERTICES[face][v];

                        glm::vec3 p(ChunkPosition.x + (x - 1) + off.x,
                                    y + off.y,
                                    ChunkPosition.z + (z - 1) + off.z);

                        quad[v].position = glm::vec4(p, 1.0f);
                        quad[v].blockType = BLOCK_TYPES[(int)currentBlock][(int)face];
                        quad[v].light = mg.fb->DirectionalLight[face] * vAO[v];
                        quad[v].uv = QUAD_UVS[v];
                    }

                    auto& targetMesh = (currentBlock == BlockID::WATER) ? waterMesh : solidMesh;

                    constexpr int indices[6] = {0, 1, 2, 2, 3, 0};

                    for (int i = 0; i < 6; i++)
                        targetMesh.push_back(quad[indices[i]]);
                }
            }
        }
    }
}

void Chunk::UpdateMeshWithAO(const std::unordered_map<uint64_t, Chunk>& worldChunks,
                             // const glm::vec3& renderPos,
                             int numThreads) {
    FullBlock fb;
    TriangleCount = 0;
    NeighborGrid neighbors(worldChunks, pos.x, pos.z);

    std::vector<std::vector<Vertex>> solidThreadBuffers(numThreads);
    std::vector<std::vector<Vertex>> waterThreadBuffers(numThreads);
    // Setup the Mesh Generation Context
    meshGenContext MGC(*this, neighbors, fb);

    // --- Threading ---
    std::vector<std::thread> threads;
    int slice = CHUNK_HEIGHT / numThreads;
    for (int t = 0; t < numThreads; ++t) {
        int y1 = (t == numThreads - 1) ? CHUNK_HEIGHT : (t + 1) * slice;

        threads.emplace_back(AOMeshing,  // function pointer
                             t * slice,
                             y1,
                             std::ref(waterThreadBuffers[t]),  // pass by reference
                             std::ref(solidThreadBuffers[t]),  // pass by reference
                             std::ref(MGC)                     // mg context by reference
        );
    }

    for (auto& th : threads)
        th.join();

    // --- Flatten buffers ---
    Solid.Mesh.clear();
    for (auto& b : solidThreadBuffers)
        Solid.Mesh.insert(Solid.Mesh.end(), b.begin(), b.end());
    Water.Mesh.clear();
    for (auto& b : waterThreadBuffers)
        Water.Mesh.insert(Water.Mesh.end(), b.begin(), b.end());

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
    switch (face) {
        case 0:
            z++;
            break;  // Front
        case 1:
            z--;
            break;  // Back
        case 2:
            x++;
            break;  // Right
        case 3:
            x--;
            break;  // Left
        case 4:
            y++;
            break;  // Top
        case 5:
            y--;
            break;  // Bottom
    }
}

BlockID fillgrid(int gx, int y, int gz, const Chunk* Chunkptrs[3][3]) {
    int cxOff = 0;
    if (gx < 0)
        cxOff = -1;
    else if (gx >= CHUNK_WIDTH)
        cxOff = 1;

    int czOff = 0;
    if (gz < 0)
        czOff = -1;
    else if (gz >= CHUNK_DEPTH)
        czOff = 1;

    const Chunk* c = Chunkptrs[cxOff + 1][czOff + 1];
    if (!c)
        return BlockID::AIR;

    int lx = (gx + CHUNK_WIDTH) % CHUNK_WIDTH;
    int lz = (gz + CHUNK_DEPTH) % CHUNK_DEPTH;

    return c->At(lx, y, lz);
};

NeighborGrid::NeighborGrid(const std::unordered_map<uint64_t, Chunk>& Chunks, int cx, int cz) {
    const Chunk* Chunkptrs[3][3] = {};

    // Fetch 3x3 chunk pointer grid
    for (int dx = -1; dx <= 1; dx++) {
        for (int dz = -1; dz <= 1; dz++) {
            const auto key = ChunkKey(ivecXZ{.x = (cx + dx), .z = (cz + dz)});
            const auto it = Chunks.find(key);

            Chunkptrs[dx + 1][dz + 1] = (it != Chunks.end()) ? &it->second : nullptr;
        }
    }

    // Fill padded meshing volume
    for (int y = 0; y < CHUNK_HEIGHT; y++) {
        for (int z = -1; z <= CHUNK_DEPTH; z++) {
            for (int x = -1; x <= CHUNK_WIDTH; x++) {
                ChunkGrid[x + 1][y][z + 1] = fillgrid(x, y, z, Chunkptrs);
            }
        }
    }
}
