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






// Reloads world chunks
void World::UpdateWorld() {
    std::cerr << "Updating world"<<std::endl;
    int r = RENDER_DIST;
    // Check all chunks who reside within
    // a circle with a radius of 'r'
    for (int i = -r; i <= r; i++) {
        for (int j = -r; j <= r; j++) {
            if (i * i + j * j <= r * r) {

                int cx = CurrentChunkX + i;
                int cz = CurrentChunkZ + j;
                LoadChunk(cx, cz);

            }
        }
    }

    // Loop over all loaded chunks
    for (auto it = Chunks.begin(); it != Chunks.end();) {
        Chunk& chunk = it->second;

        int dx = chunk.cx - CurrentChunkX;
        int dz = chunk.cz - CurrentChunkZ;

        // Check if chunk is outside the circle
        if (dx * dx + dz * dz > r * r) {
            SaveChunk(chunk.cx, chunk.cz);
            it = Chunks.erase(it);
        } else {
            ++it;
        }
    }
    std::cerr << "Finished updating world"<<std::endl;


}





inline int floorDiv(int a, int b) {
    return (a >= 0) ? a / b : ((a - b + 1) / b);
}








void World::UpdateSuperChunkMesh(int superChunkX, int superChunkZ) {
    // Superchunk key
    int sx = floorDiv(superChunkX,4);
    int sz = floorDiv(superChunkZ,4);

    Mesh& Solid = SuperChunksSolid[ChunkKey(sx, sz)];
    Mesh& Water = SuperChunksWater[ChunkKey(sx, sz)];

    Solid.Mesh.clear();
    Water.Mesh.clear();

    // Number of chunks per superchunk
    const int superchunkSize = 4;

    // Compute superchunk world offset
    glm::vec3 superOffset(
        float(sx * 16 * superchunkSize),
        0.0f,
        float(sz * 16 * superchunkSize)
    );

    // Iterate over all chunks inside the superchunk
    for (int dx = 0; dx < superchunkSize; dx++) {
        for (int dz = 0; dz < superchunkSize; dz++) {
            int chunkX = sx * superchunkSize + dx;
            int chunkZ = sz * superchunkSize + dz;

            auto chunkIt = Chunks.find(ChunkKey(chunkX, chunkZ));
            if (chunkIt == Chunks.end()) continue;

            Chunk& c = chunkIt->second;

            // Compute the chunk's offset inside the superchunk
            glm::vec3 chunkOffset(
                float(dx * 16),
                0.0f,
                float(dz * 16)
            );

            // Add vertices from the chunk to the superchunk mesh
            for (const Vertex& v : c.Solid.Mesh) {
                Vertex offsetV = v;
                offsetV.position += glm::vec4(superOffset + chunkOffset, 0.0f);
                Solid.Mesh.push_back(offsetV);
            }

            for (const Vertex& v : c.Water.Mesh) {
                Vertex offsetV = v;
                offsetV.position += glm::vec4(superOffset + chunkOffset, 0.0f);
                Water.Mesh.push_back(offsetV);
            }
        }
    }

    Solid.vertexCount = Solid.Mesh.size();
    Water.vertexCount = Water.Mesh.size();

    UploadMeshToGPU(Solid.VAO, Solid.VBO, Solid.Mesh);
    UploadMeshToGPU(Water.VAO, Water.VBO, Water.Mesh);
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










void World::ReadIndexFile() {
    ChunksIndex.clear();

    std::ifstream inputFile(WorldFilePath + "/world.idx",std::ios::binary | std::ios::in);

    //std::ifstream inputFile(WorldFilePath + "/world.idx", std::ios::binary);
    if (!inputFile.is_open()) {
        std::cout << "Index file not found, creating new world and index file" << std::endl;

        // Create an empty index file
        std::ofstream indexOut(WorldFilePath + "/world.idx", std::ios::binary | std::ios::trunc);

        if (!indexOut.is_open()) 
        std::cerr << "Failed to create new index file!" << std::endl;
        //indexOut.close(); 
        return; 
    }


    uint64_t key, value;
    while (inputFile.read(reinterpret_cast<char*>(&key), sizeof(uint64_t))) {
        if (inputFile.read(reinterpret_cast<char*>(&value), sizeof(uint64_t))) {
            ChunksIndex[key] = value;
        } else {
            std::cerr << "Error: Unexpected end of file" << std::endl;
            break;
        }
    }

    std::cout << "Successfully read " << ChunksIndex.size() << " chunks from index." << std::endl;
    inputFile.close();
}




void World::CheckCurrentChunk(float x, float z) {
    int cx, cz;
    ChunkPos(x, z, cx, cz);

    if (CurrentChunkX != cx || CurrentChunkZ != cz) {
        CurrentChunkX = cx;
        CurrentChunkZ = cz;
        // Reload the world if we moved out of the chunk
        UpdateWorld();
    }
}

World::~World() {
    // Save all chunks
    for (auto& [key, chunk] : Chunks) {
        if (chunk.dirty) {
            SaveChunk(chunk.cx, chunk.cz);
        }
    }

    // Close blocks file
    if (file.is_open()) {
        file.flush();
        file.close();
    }

    // Save index file
    std::ofstream indexOut(WorldFilePath + "/world.idx",std::ios::binary | std::ios::trunc);
    if (indexOut.is_open()) {

        for (auto& [key, offset] : ChunksIndex) {

            indexOut.write(reinterpret_cast<const char*>(&key),sizeof(uint64_t));
            indexOut.write(reinterpret_cast<const char*>(&offset),sizeof(uint64_t));
        }
        indexOut.flush();
        indexOut.close();
    }
}

World::World(int a, const std::string& path) {
    WorldFilePath = path;
    RENDER_DIST = a;
    std::cout << "Opening world files..." << std::endl;
    std::error_code ec;
    std::filesystem::create_directories(WorldFilePath, ec);
    if (ec) {
        std::cerr << "Failed to create world directory: " << WorldFilePath << std::endl;
        std::exit(1);
    }
    // Ensure world.dat exists
    std::ifstream check(WorldFilePath + "/world.dat", std::ios::binary);
    if (!check.is_open()) {
        std::ofstream create(WorldFilePath + "/world.dat", std::ios::binary);
        create.close();
    }
    check.close();


    // Open for reading and writing
    file.open(WorldFilePath + "/world.dat",std::ios::binary | std::ios::in | std::ios::out);
    if (!file.is_open()) {
        std::cerr << "Failed to open world.dat!" << std::endl;
        std::exit(1);
    }

       std::cout << "Reading index..." << std::endl;
    ReadIndexFile();
    std::cout << "Updating world..." << std::endl;
    UpdateWorld();
    std::cerr << "Constructed world successfully"<<std::endl;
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

// Load a specific chunk from file by it's address
void World::LoadChunk(int cx, int cz) {
    uint64_t key = ChunkKey(cx, cz);

    // Check if chunk already loaded
    if (Chunks.find(key) != Chunks.end()) return;

    // Create temporary chunk obj
    Chunk temp(cx, cz);

    // Look for chunk Adress
    auto indexIt = ChunksIndex.find(key);

    // Check if chunk has been created before
    if (indexIt != ChunksIndex.end()) {
        // Chunk exists on disk
        file.clear();
        //Point towards chunk data
        file.seekg(indexIt->second);
        if (file.good()) {
            //found chunk data
            file.read(reinterpret_cast<char*>(temp.blocks), sizeof(temp.blocks));
            temp.data = true;
        } else std::cerr << "Failed to seek chunk data" << std::endl;

    }
    // Set it to dirty to build it's mesh in game loop
    temp.dirty = true;
    // Finally adding the temporary chunks to the map
    Chunks.emplace(key, std::move(temp));
    notifyNeighbors(cx,cz);
}



// Save a specific chunk to file along with it's address
void World::SaveChunk(int cx, int cz) {
    uint64_t key = ChunkKey(cx, cz);

    notifyNeighbors(cx,cz);
    auto it = Chunks.find(key);

    // Check chunk existance
    if (it == Chunks.end()) return;


    file.clear();
    Chunk& chunk = it->second;

    auto indexIt = ChunksIndex.find(key);
    std::streampos Address;


    // Check Adress Existance
    if (indexIt != ChunksIndex.end()) {
        // Get the offset
        Address = indexIt->second;
        // Go to specific address
        file.seekp(Address);
    } else {
        // Go to file end
        file.seekp(0, std::ios::end);
        // Set of offest to index file end
        Address = file.tellp();
        // Add new chunk address
        ChunksIndex[key] = (uint64_t)Address;
    }

    // Overrite any chunk data
    file.write(reinterpret_cast<const char*>(chunk.blocks), sizeof(chunk.blocks));

    if (file.good()) file.flush();
    else std::cerr << "Failed to save chunk " << key << std::endl;
    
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
