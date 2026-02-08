#include "world_gen.h"
#include <filesystem>




void ChunkPos(float x, float z, int& cx, int& cz) {

    cx = (int)std::floor(x * 0.0625f);
    cz = (int)std::floor(z * 0.0625f);
}

void LocalPos(float x, float z, int& lx, int& lz) {
    lx = (int)floor(x) & 15; // CHUNK_WIDTH-1
    lz = (int)floor(z) & 15; // CHUNK_DEPTH-1
}

uint64_t ChunkKey(int32_t x, int32_t z) {
    // Returns a key based on chunk position.
    return (uint64_t(uint32_t(x)) << 32) | uint32_t(z);
}

void NotChunkKey(uint64_t key, int32_t& x, int32_t& z) {
    // Returns chunk position based on key.
    x = int32_t(uint32_t(key >> 32)); 
    z = int32_t(uint32_t(key & 0xFFFFFFFF)); 
}












inline int floorDiv(int a, int b) {
    return (a >= 0) ? a / b : ((a - b + 1) / b);
}























void World::UpdateWorld(glm::vec2 pos) {
    int cx, cz;
    ChunkPos(pos.x, pos.y, cx, cz);
    if (CurrentChunkPos == glm::vec2(cx,cz)) return;


    // Reload the world if we moved out of the chunk
    CurrentChunkPos = glm::vec2(cx,cz);

    // Reloads world chunks

    std::cerr << "Updating world"<<std::endl;

    // Check all chunks who reside within a circle with a radius of 'r'
    for (int i = -RENDER_DIST; i <= RENDER_DIST; i++) {
        for (int j = -RENDER_DIST; j <= RENDER_DIST; j++) {
            if (i * i + j * j <= RENDER_DIST*RENDER_DIST) {

                int cx = CurrentChunkPos.x  + i;
                int cz = CurrentChunkPos.y  + j;
                LoadChunk(cx, cz);


            }
        }
    }

    // Loop over all loaded chunks
    for (auto it = Chunks.begin(); it != Chunks.end(); ) {
        Chunk& chunk = it->second;

        int dx = chunk.cx - CurrentChunkPos.x;
        int dz = chunk.cz - CurrentChunkPos.y;

        if (dx*dx + dz*dz > RENDER_DIST*RENDER_DIST) {
            SaveChunk(chunk.cx, chunk.cz);
            it = Chunks.erase(it);   // erase safely
        } else {
            ++it;
        }
    }
    std::cerr << "Finished updating world"<<std::endl;

}

World::~World() {
    SaveWorld();
}





World::World(int a, const std::string& path) {

    FolderPath = path;
    RENDER_DIST = a;
    LoadWorld();
    std::cout << "Constructed world successfully"<<std::endl;
}





void World::LoadWorld() {

    std::cerr << "Opening world files..." << std::endl;

    // Ensure world.dat exists
    std::ifstream check(FolderPath + "/world.dat", std::ios::binary);
    if (!check.is_open()) {
        std::ofstream create(FolderPath + "/world.dat", std::ios::binary);
        create.close();
    }
    check.close();


    // Open for reading and writing
    file.open(FolderPath + "/world.dat",std::ios::binary | std::ios::in | std::ios::out);

    if (!file.is_open()) {
        throw std::runtime_error("Failed to open world.dat!");
    }


    std::cout << "Reading index..." << std::endl;

    ChunksIndex.clear();

    std::ifstream inputFile(FolderPath + "/world.idx",std::ios::binary | std::ios::in);

    if (!inputFile.is_open()) {
        std::cout << "Index file not found!\n creating new world and index file..." << std::endl;

        // Create an empty index file
        std::ofstream indexOut(FolderPath + "/world.idx", std::ios::binary | std::ios::trunc);

        if (!indexOut.is_open()) {
            
            std::filesystem::remove(FolderPath + "/world.idx");
            throw std::runtime_error("Failed to create new index file!");

        }
        indexOut.close();
        // Reopen for reading
        inputFile.open(FolderPath + "/world.idx", std::ios::binary);
        if (!inputFile.is_open()) {
            throw std::runtime_error("Failed to reopen index file!");
        }
    }


    uint64_t key, value;
    while (inputFile.read(reinterpret_cast<char*>(&key), sizeof(uint64_t))) {
        if (inputFile.read(reinterpret_cast<char*>(&value), sizeof(uint64_t))) {
            ChunksIndex[key] = value;
        } else {
            throw std::runtime_error("Error: Unexpected end of file...");

        }
    }

    std::cerr << "Successfully read " << ChunksIndex.size() << " chunks from index." << std::endl;
    inputFile.close();


    std::cerr << "Loading the world..." << std::endl;







    // Check all chunks who reside withi a circle with a radius of RENDER_DIST
    for (int i = -RENDER_DIST; i <= RENDER_DIST; i++) {
        for (int j = -RENDER_DIST; j <= RENDER_DIST; j++) {

            if (i * i + j * j <= RENDER_DIST*RENDER_DIST) {

                int cx = CurrentChunkPos.x + i;
                int cz = CurrentChunkPos.y + j;
                LoadChunk(cx, cz);

            }
        }
    }


    std::cerr << "World loaded"<<std::endl;

}





void World::CreateChunk(int cx, int cz) {

    Chunk tempChunk(cx, cz);
    uint64_t key = ChunkKey(cx,cz);
    // Insert  the new address.
    ChunksIndex[key] = ChunksIndex.size()* sizeof(tempChunk.blocks);

    tempChunk.data = false;
    tempChunk.dirty = true;

    Chunks.emplace(key, std::move(tempChunk));
}






void World::SaveWorld() {

    // Loop over all loaded chunks
    for (auto& [key, chunk] : Chunks) {
        SaveChunk(chunk.cx, chunk.cz);
    }

    std::ofstream outputFile(FolderPath + "/world.idx",std::ios::binary | std::ios::trunc);

    for (auto& [key,value] : ChunksIndex) {


        outputFile.write(reinterpret_cast<const char*>(&key), sizeof(uint64_t));
        outputFile.write(reinterpret_cast<const char*>(&value), sizeof(uint64_t));


        if(!outputFile) {
             throw std::runtime_error("Error writing world index file");

        }
    }
    
    std::cerr << "Successfully saved" << ChunksIndex.size() << " chunks to index." << std::endl;
    outputFile.close();
}




// Load a specific chunk from file by it's address
void World::LoadChunk(int cx, int cz) {
    
    file.clear();
    uint64_t key = ChunkKey(cx, cz);

    //Return if Chunk already loaded
    if (Chunks.find(key) != Chunks.end()) return;


    


    auto indexIt = ChunksIndex.find(key);

    // If chunk is new
    if (indexIt == ChunksIndex.end()) {
        CreateChunk(cx,cz);
    } 
    // If chunk is old
    else {
        Chunk tempChunk(cx, cz);
        file.clear();
        file.seekg(indexIt->second);
        if (!file.good()) {
            throw std::runtime_error("Error cannot find data of chunk ");
        }
        file.read(reinterpret_cast<char*>(tempChunk.blocks), sizeof(tempChunk.blocks));
        tempChunk.data = true;
        tempChunk.dirty = true;
        notifyNeighbors(cx, cz);
        Chunks.emplace(key, std::move(tempChunk));
    }

}







// Save a specific chunk to file along with it's address
void World::SaveChunk(int cx, int cz) {

    file.clear();

    uint64_t key = ChunkKey(cx, cz);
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
    file.write(reinterpret_cast<const char*>(chunk->blocks), sizeof(chunk->blocks));

    if (!file.good()) {
        throw std::runtime_error("Failed to save chunk");
    }
    file.flush();
    
}


void World::BreakBlock(int x, int y, int z) {

    int chunkX, chunkZ;
    ChunkPos(x, z, chunkX, chunkZ);

    int localX, localZ;
    LocalPos(x,z,localX,localZ);

    uint64_t key = ChunkKey(chunkX, chunkZ);

    if (Chunks.find(key) != Chunks.end()) {
        Chunks[key].blocks[localX][y][localZ] = AIR;
        Chunks[key].dirty = true;

        // Only update neighbors immediately if on chunk boundary
        if (localX == 0 || localX == 15 || localZ == 0 || localZ == 15) {
            notifyNeighbors(chunkX,chunkZ);
        }
             
    }

}

void World::PlaceTree(const uint8_t tree[5][7][5], int worldX, int worldY, int worldZ) {

    for (int x = 0; x < 5; x++) {
        for (int y = 0; y < 7; y++) {
            for (int z = 0; z < 5; z++) {
                uint8_t block = tree[x][y][z];

                if (block == AIR) continue;

                int wx = worldX + x - 2;
                int wy = worldY + y;
                int wz = worldZ + z - 2;

                // Skip out-of-world heights
                if (wy < 0 || wy >= CHUNK_HEIGHT) continue;

                // Determine which chunk this voxel belongs to
                int cx, cz;
                ChunkPos(wx, wz, cx, cz);
                uint64_t key = ChunkKey(cx, cz);
                Chunk *chunk;
                auto it = Chunks.find(key);
                if (it == Chunks.end()) {
                    Chunk c(cx,cz);
                    Chunks[key] = c;  
                    chunk = &Chunks[key];
                    chunk->data = false;
                } else {
                chunk = &it->second;
                }



                // Calculate safe local coordinates within the chunk
                int lx = wx - cx * CHUNK_WIDTH;
                int lz = wz - cz * CHUNK_DEPTH;

                // Extra safety check (should never trigger if ChunkPos is correct)
                if (lx < 0 || lx >= CHUNK_WIDTH || lz < 0 || lz >= CHUNK_DEPTH) continue;

                // Place the block
                chunk->blocks[lx][wy][lz] = block;
                chunk->dirty = true;
            }
        }
    }
}






void World::notifyNeighbors(int cx, int cz) {
    // more efficient according to gemeni
    int dx[] = {1, -1, 0, 0};
    int dz[] = {0, 0, 1, -1};

    for (int i = 0; i < 4; i++) {
        uint64_t key = ChunkKey(cx + dx[i], cz + dz[i]);
        
        auto it = Chunks.find(key);
        if (it != Chunks.end()) {

            it->second.dirty = true;
            it->second.needsrecacl = true;
        }
    }
}





void World::DrawChunks() {

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    // Solid blocks
    for (auto& pair : Chunks) pair.second.DrawChunk();

    glBindVertexArray(0);

    // Water blocks (transparent)
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (auto& pair : Chunks) pair.second.DrawWater();
    
    glBindVertexArray(0);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

