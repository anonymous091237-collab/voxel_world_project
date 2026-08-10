#include "world_gen.h"

#include <cmath>
#include <filesystem>
#include <iostream>

ivecXZ ChunkPos(float x, float z) {
    return {.x = (int)(std::floor(x * INV_CHUNK_WIDTH)),
            .z = (int)(std::floor(z * INV_CHUNK_DEPTH))};
}

//================================================================
//
//================================================================
ivecXZ LocalPos(fvecXZ pos) {
    return {.x = (int)(std::floor(pos.x)) & (CHUNK_WIDTH - 1),
            .z = (int)(std::floor(pos.z)) & (CHUNK_DEPTH - 1)};
}

//================================================================
//
//================================================================
// Returns a key based on chunk position.
uint64_t ChunkKey(ivecXZ chunk_pos) {
    return (uint64_t(uint32_t(chunk_pos.x)) << 32) | uint32_t(chunk_pos.z);
}

//================================================================
//
//================================================================
ivecXZ NotChunkKey(uint64_t key) {
    return {.x = int32_t(uint32_t(key >> 32)), .z = int32_t(uint32_t(key & 0xFFFFFFFFULL))};
}

//================================================================
//
//================================================================
inline int floorDiv(int a, int b) {
    return (a >= 0) ? a / b : ((a - b + 1) / b);
}

//================================================================
//
//================================================================
void World::UpdateWorld(ivecXZ pos) {
    const ivecXZ chunk_pos = ChunkPos((float)pos.x, (float)pos.z);
    // check if we still in the same chunk
    if (CurrentChunkPos.x == chunk_pos.x && CurrentChunkPos.z == chunk_pos.z) {
        return;
    }

    // Reload the world if we moved out of the chunk
    CurrentChunkPos = chunk_pos;


    std::cerr << "Updating world...\n";

    // Check all chunks who reside within a circle with a radius of 'r'
    for (int i = -RENDER_DIST; i <= RENDER_DIST; i++) {
        for (int j = -RENDER_DIST; j <= RENDER_DIST; j++) {
            if ((i * i) + (j * j) <= RENDER_DIST * RENDER_DIST) {
                LoadChunk({.x = (CurrentChunkPos.x + i), .z = (CurrentChunkPos.z + j)});
            }
        }
    }

    // Loop over all loaded chunks
    for (auto it = Chunks.begin(); it != Chunks.end();) {
        Chunk& chunk = it->second;

        const ivecXZ dpos = {.x = (chunk.pos.x - CurrentChunkPos.x),
                             .z = (chunk.pos.z - CurrentChunkPos.z)};

        if (((dpos.x * dpos.x) + (dpos.z * dpos.z)) > (RENDER_DIST * RENDER_DIST)) {
            SaveChunk({.x = chunk.pos.x, .z = chunk.pos.z});


            it = Chunks.erase(it);  // erase safely
        } else {
            ++it;
        }
    }
    std::cerr << "Finished updating world\n";
}

//================================================================
//
//================================================================
World::~World() {
    SaveWorld();
}

//================================================================
//
//================================================================
World::World(int render_dist, std::string path) : RENDER_DIST(render_dist), path(std::move(path)) {
    LoadWorld();
    std::cout << "Constructed world successfully\n";
}

//================================================================
//
//================================================================
void World::LoadWorld() {
    namespace fs = std::filesystem;


    std::cerr << "Opening world files...\n";

    //=======================================================

    if (!fs::exists(path)) {
        std::cerr << " path: " << fs::absolute(path)
                  << "doesn't exist\n"
                     "creating new directory...\n";
        fs::create_directories(path);
    }

    //=======================================================
    // Ensure world exists
    const std::string worldDataPath = path + "/world.dat";
    const std::string worldIndexPath = path + "/world.idx";


    //=======================================================
    // loading files
    //=======================================================

    // create world.dat if it doesn't exist
    if (!fs::exists(worldDataPath)) {
        std::ofstream create(worldDataPath, std::ios::binary);
        std::cout << "Data file not found!\n"
                     "Creating new data file...\n";
        if (!create) {
            throw std::runtime_error("Failed to create world.dat!");
        }
    }

    // open world.dat  read/write
    file.open(worldDataPath, std::ios::binary | std::ios::in | std::ios::out);

    if (!file.is_open()) {
        throw std::runtime_error("Failed to open world.dat!");
    }


    // create index file if it doesn't exist
    if (!fs::exists(worldIndexPath)) {
        std::cout << "Index file not found!\n"
                     "Creating new index file...\n";

        std::ofstream indexOut(worldIndexPath, std::ios::binary);

        if (!indexOut) {
            throw std::runtime_error("Failed to create index file!");
        }
    }


    // open world.idx readonly
    std::ifstream inputFile(worldIndexPath, std::ios::binary);

    if (!inputFile.is_open()) {
        throw std::runtime_error("Failed to open index file!");
    }


    //=======================================================
    //  files loaded
    //=======================================================


    uint64_t key;
    uint64_t offset;


    std::cerr << "Reading index...\n";

    ChunksIndex.clear();

    while (inputFile.read(reinterpret_cast<char*>(&key), sizeof(key))) {
        if (!inputFile.read(reinterpret_cast<char*>(&offset), sizeof(offset))) {
            throw std::runtime_error("Corrupted world.idx: incomplete entry.");
        }

        ChunksIndex[key] = offset;
    }
    std::cerr << "Successfully read " << ChunksIndex.size() << " chunks from index.\n";
    inputFile.close();


    std::cerr << "Loading the world...\n";


    // Check all chunks who reside withi a circle with a radius of RENDER_DIST
    for (int i = -RENDER_DIST; i <= RENDER_DIST; i++) {
        for (int j = -RENDER_DIST; j <= RENDER_DIST; j++) {
            if (((i * i) + (j * j)) <= (RENDER_DIST * RENDER_DIST)) {
                LoadChunk({.x = CurrentChunkPos.x + i, .z = CurrentChunkPos.z + j});
            }
        }
    }

    std::cerr << "World loaded\n";
}

//================================================================
//
//================================================================
void World::CreateChunk(ivecXZ chunk_pos) {
    Chunk tempChunk(chunk_pos);
    const uint64_t key = ChunkKey(chunk_pos);

    file.clear();
    file.seekp(0, std::ios::end);


    const uint64_t offset = static_cast<uint64_t>(file.tellp());

    ChunksIndex[key] = offset;

    ChunkHeader emptyHeader{};  // terrainGenerated = 0
    file.write(reinterpret_cast<const char*>(&emptyHeader), sizeof(emptyHeader));
    // Write placeholder immediately so the offset is reserved
    static const std::array<BlockID, size_t(CHUNK_WIDTH * CHUNK_HEIGHT * CHUNK_DEPTH)> empty{};

    file.write(reinterpret_cast<const char*>(empty.data()), sizeof(empty));
    file.flush();

    tempChunk.data = false;
    tempChunk.dirty = true;
    Chunks.emplace(key, std::move(tempChunk));
}

//================================================================
//
//================================================================
void World::SaveWorld() {
    // Loop over all loaded chunks
    for (auto& [key, chunk] : Chunks) {
        SaveChunk(chunk.pos);
    }

    std::ofstream outputFile(path + "/world.idx", std::ios::binary | std::ios::trunc);

    for (auto& [key, value] : ChunksIndex) {
        outputFile.write(reinterpret_cast<const char*>(&key), sizeof(uint64_t));
        outputFile.write(reinterpret_cast<const char*>(&value), sizeof(uint64_t));

        if (!outputFile) {
            throw std::runtime_error("Error writing world index file");
        }
    }

    std::cerr << "Successfully saved" << ChunksIndex.size() << " chunks to index.\n";
    outputFile.close();
}

//================================================================
//
//================================================================
// Load a specific chunk from file by it's address
void World::LoadChunk(ivecXZ chunk_pos) {
    file.clear();
    uint64_t key = ChunkKey(chunk_pos);

    // Return if Chunk already loaded
    if (Chunks.contains(key)) {
        return;
    }

    auto indexIt = ChunksIndex.find(key);

    // If chunk is new
    if (indexIt == ChunksIndex.end()) {
        CreateChunk(chunk_pos);
    }
    // If chunk is old
    else {
        Chunk tempChunk(chunk_pos);
        file.clear();
        file.seekg(indexIt->second);


        ChunkHeader header{};

        if (!file.good()) {
            throw std::runtime_error("Error reading chunk data");
        }
        file.read(reinterpret_cast<char*>(&header), sizeof(header));
        file.read(reinterpret_cast<char*>(tempChunk.blocks.data()), sizeof(tempChunk.blocks));


        tempChunk.data = header.terrainGenerated != 0;


        tempChunk.dirty = true;
        notifyNeighbors(chunk_pos);
        Chunks.emplace(key, std::move(tempChunk));
    }
}

//================================================================
//
//================================================================


// Save a specific chunk to file along with it's address
void World::SaveChunk(ivecXZ chunk_pos) {
    file.clear();
    uint64_t key = ChunkKey(chunk_pos);
    auto it = Chunks.find(key);


    if (it == Chunks.end()) {
        throw std::runtime_error("chunk doesn't exist");
    }


    Chunk* chunk = &it->second;
    auto indexIt = ChunksIndex.find(key);
    if (indexIt == ChunksIndex.end()) {
        throw std::runtime_error("chunk address doesn't exist");
    }


    ChunkHeader header{};
    header.terrainGenerated = chunk->data ? 1 : 0;

    file.seekp(indexIt->second);
    file.write(reinterpret_cast<const char*>(&header), sizeof(header));
    file.write(reinterpret_cast<const char*>(chunk->blocks.data()), sizeof(chunk->blocks));

    if (!file.good()) {
        throw std::runtime_error("Failed to save chunk");
    }
    file.flush();
}

/*void World::SaveChunk(ivecXZ chunk_pos) {
    file.clear();

    uint64_t key = ChunkKey(chunk_pos);
    auto it = Chunks.find(key);

    if (it == Chunks.end()) {
        throw std::runtime_error("Error chunk doesn't exist cannot save it");
    }
    Chunk* chunk = &it->second;

    auto indexIt = ChunksIndex.find(key);

    if (indexIt == ChunksIndex.end()) {
        throw std::runtime_error("Error chunk address doesn't exist cannot save it");
    }

    file.seekp(indexIt->second);
    file.write(reinterpret_cast<const char*>(chunk->blocks.data()), sizeof(chunk->blocks));

    if (!file.good()) {
        throw std::runtime_error("Failed to save chunk");
    }
    file.flush();
}*/

//================================================================
//
//================================================================
void World::BreakBlock(int x, int y, int z) {
    const ivecXZ chunkPos = ChunkPos((float)x, (float)z);


    const ivecXZ localPos =
        LocalPos(fvecXZ{.x = static_cast<float>(x), .z = static_cast<float>(z)});


    const auto key = ChunkKey(chunkPos);

    if (Chunks.find(key) != Chunks.end()) {
        Chunks[key].Set(localPos.x, y, localPos.z, BlockID::AIR);
        Chunks[key].dirty = true;

        // Only update neighbors immediately if on chunk boundary

        if (localPos.x == 0 || localPos.x == CHUNK_WIDTH - 1 || localPos.z == 0 ||
            localPos.z == CHUNK_DEPTH - 1) {
            notifyNeighbors(chunkPos);
        }
    }
}

//================================================================
//
//================================================================
void World::PlaceTree(const Structure& tree, int worldX, int worldY, int worldZ) {
    for (int x = 0; x < tree.width; x++) {
        for (int y = 0; y < tree.height; y++) {
            for (int z = 0; z < tree.depth; z++) {
                const auto block = static_cast<BlockID>(tree.At(x, y, z));

                if (block == BlockID::AIR) {
                    continue;
                }

                int wx = worldX + x - 2;
                int wy = worldY + y;
                int wz = worldZ + z - 2;

                // Skip out-of-world heights
                if (wy < 0 || wy >= CHUNK_HEIGHT) {
                    continue;
                }
                // Determine which chunk this voxel belongs to
                const ivecXZ chunkPos = ChunkPos(wx, wz);

                const uint64_t key = ChunkKey(chunkPos);


                Chunk* chunk;

                auto it = Chunks.find(key);
                if (it == Chunks.end()) {
                    Chunk temp(chunkPos);
                    Chunks[key] = temp;
                    chunk = &Chunks[key];
                    chunk->data = false;
                } else {
                    chunk = &it->second;
                }

                // Calculate safe local coordinates within the chunk
                const ivecXZ localPos = {.x = wx - (chunkPos.x * CHUNK_WIDTH),
                                         .z = wz - (chunkPos.z * CHUNK_DEPTH)};


                // Extra safety check (should never trigger if ChunkPos is
                // correct)
                if (localPos.x < 0 || localPos.x >= CHUNK_WIDTH || localPos.z < 0 ||
                    localPos.z >= CHUNK_DEPTH) {
                    continue;
                }
                // Place the block
                chunk->Set(localPos.x, wy, localPos.z, block);
                chunk->dirty = true;
            }
        }
    }
}

//================================================================
//
//================================================================
void World::notifyNeighbors(ivecXZ chunk_pos) {
    // more efficient according to gemeni
    int dx[4] = {1, -1, 0, 0};
    int dz[4] = {0, 0, 1, -1};

    for (int i = 0; i < 4; i++) {
        uint64_t key = ChunkKey({.x = chunk_pos.x + dx[i], .z = chunk_pos.z + dz[i]});

        auto it = Chunks.find(key);
        if (it != Chunks.end()) {
            it->second.dirty = true;
        }
    }
}

//================================================================
//
//================================================================
void World::DrawChunks() {
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    // Solid blocks
    for (auto& pair : Chunks)
        pair.second.DrawChunk();

    glBindVertexArray(0);

    // Water blocks (transparent)
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (auto& pair : Chunks)
        pair.second.DrawWater();

    glBindVertexArray(0);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}
