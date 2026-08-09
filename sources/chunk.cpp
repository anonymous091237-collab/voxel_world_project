#include "chunk.hpp"

#include <world_gen.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>

#include "common.hpp"
#include "mesh.h"
#include "noise.h"

const std::array<float, 1000> specialFunc = {
    0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,
    0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,
    0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.0,
    0.0,   0.0,   0.0,   0.0,   0.0,   0.0,   0.001, 0.001, 0.001, 0.001, 0.001, 0.001, 0.001,
    0.001, 0.001, 0.001, 0.001, 0.001, 0.001, 0.001, 0.001, 0.001, 0.001, 0.001, 0.001, 0.001,
    0.001, 0.001, 0.001, 0.001, 0.001, 0.001, 0.001, 0.001, 0.001, 0.001, 0.001, 0.001, 0.002,
    0.002, 0.002, 0.002, 0.002, 0.002, 0.002, 0.002, 0.002, 0.002, 0.002, 0.002, 0.002, 0.002,
    0.002, 0.002, 0.002, 0.002, 0.002, 0.002, 0.002, 0.003, 0.003, 0.003, 0.003, 0.003, 0.003,
    0.003, 0.003, 0.003, 0.003, 0.003, 0.003, 0.003, 0.003, 0.003, 0.003, 0.003, 0.004, 0.004,
    0.004, 0.004, 0.004, 0.004, 0.004, 0.004, 0.004, 0.004, 0.004, 0.004, 0.004, 0.004, 0.005,
    0.005, 0.005, 0.005, 0.005, 0.005, 0.005, 0.005, 0.005, 0.005, 0.005, 0.005, 0.006, 0.006,
    0.006, 0.006, 0.006, 0.006, 0.006, 0.006, 0.006, 0.006, 0.006, 0.007, 0.007, 0.007, 0.007,
    0.007, 0.007, 0.007, 0.007, 0.007, 0.007, 0.008, 0.008, 0.008, 0.008, 0.008, 0.008, 0.008,
    0.008, 0.008, 0.009, 0.009, 0.009, 0.009, 0.009, 0.009, 0.009, 0.009, 0.01,  0.01,  0.01,
    0.01,  0.01,  0.01,  0.01,  0.01,  0.011, 0.011, 0.011, 0.011, 0.011, 0.011, 0.011, 0.012,
    0.012, 0.012, 0.012, 0.012, 0.012, 0.012, 0.013, 0.013, 0.013, 0.013, 0.013, 0.013, 0.013,
    0.014, 0.014, 0.014, 0.014, 0.014, 0.014, 0.015, 0.015, 0.015, 0.015, 0.015, 0.015, 0.016,
    0.016, 0.016, 0.016, 0.016, 0.016, 0.017, 0.017, 0.017, 0.017, 0.017, 0.018, 0.018, 0.018,
    0.018, 0.018, 0.018, 0.019, 0.019, 0.019, 0.019, 0.019, 0.02,  0.02,  0.02,  0.02,  0.021,
    0.021, 0.021, 0.021, 0.021, 0.022, 0.022, 0.022, 0.022, 0.022, 0.023, 0.023, 0.023, 0.023,
    0.024, 0.024, 0.024, 0.024, 0.025, 0.025, 0.025, 0.025, 0.026, 0.026, 0.026, 0.026, 0.027,
    0.027, 0.027, 0.027, 0.028, 0.028, 0.028, 0.028, 0.029, 0.029, 0.029, 0.03,  0.03,  0.03,
    0.03,  0.031, 0.031, 0.031, 0.032, 0.032, 0.032, 0.032, 0.033, 0.033, 0.033, 0.034, 0.034,
    0.034, 0.035, 0.035, 0.035, 0.036, 0.036, 0.036, 0.037, 0.037, 0.037, 0.038, 0.038, 0.038,
    0.039, 0.039, 0.039, 0.04,  0.04,  0.04,  0.041, 0.041, 0.042, 0.042, 0.042, 0.043, 0.043,
    0.044, 0.044, 0.044, 0.045, 0.045, 0.046, 0.046, 0.046, 0.047, 0.047, 0.048, 0.048, 0.048,
    0.049, 0.049, 0.05,  0.05,  0.051, 0.051, 0.052, 0.052, 0.052, 0.053, 0.053, 0.054, 0.054,
    0.055, 0.055, 0.056, 0.056, 0.057, 0.057, 0.058, 0.058, 0.059, 0.059, 0.06,  0.06,  0.061,
    0.062, 0.062, 0.063, 0.063, 0.064, 0.064, 0.065, 0.066, 0.066, 0.067, 0.067, 0.068, 0.069,
    0.069, 0.07,  0.07,  0.071, 0.072, 0.072, 0.073, 0.074, 0.074, 0.075, 0.076, 0.076, 0.077,
    0.078, 0.078, 0.079, 0.08,  0.081, 0.081, 0.082, 0.083, 0.084, 0.084, 0.085, 0.086, 0.087,
    0.088, 0.088, 0.089, 0.09,  0.091, 0.092, 0.093, 0.093, 0.094, 0.095, 0.096, 0.097, 0.098,
    0.099, 0.1,   0.101, 0.102, 0.103, 0.104, 0.105, 0.106, 0.107, 0.108, 0.109, 0.11,  0.111,
    0.112, 0.113, 0.115, 0.116, 0.117, 0.118, 0.119, 0.12,  0.122, 0.123, 0.124, 0.126, 0.127,
    0.128, 0.13,  0.131, 0.132, 0.134, 0.135, 0.137, 0.138, 0.14,  0.142, 0.143, 0.145, 0.146,
    0.148, 0.15,  0.152, 0.154, 0.155, 0.157, 0.159, 0.161, 0.163, 0.165, 0.167, 0.17,  0.172,
    0.174, 0.177, 0.179, 0.182, 0.184, 0.187, 0.19,  0.192, 0.195, 0.198, 0.201, 0.205, 0.208,
    0.212, 0.215, 0.219, 0.223, 0.228, 0.232, 0.237, 0.242, 0.248, 0.254, 0.26,  0.267, 0.275,
    0.284, 0.294, 0.307, 0.323, 0.345, 0.438, 0.533, 0.559, 0.576, 0.59,  0.602, 0.613, 0.622,
    0.63,  0.638, 0.645, 0.652, 0.658, 0.664, 0.669, 0.675, 0.68,  0.684, 0.689, 0.693, 0.698,
    0.702, 0.706, 0.71,  0.713, 0.717, 0.721, 0.724, 0.727, 0.731, 0.734, 0.737, 0.74,  0.743,
    0.746, 0.749, 0.751, 0.754, 0.757, 0.759, 0.762, 0.764, 0.767, 0.769, 0.771, 0.774, 0.776,
    0.778, 0.78,  0.783, 0.785, 0.787, 0.789, 0.791, 0.793, 0.795, 0.797, 0.799, 0.8,   0.802,
    0.804, 0.806, 0.808, 0.809, 0.811, 0.813, 0.815, 0.816, 0.818, 0.82,  0.821, 0.823, 0.824,
    0.826, 0.827, 0.829, 0.83,  0.832, 0.833, 0.835, 0.836, 0.837, 0.839, 0.84,  0.842, 0.843,
    0.844, 0.846, 0.847, 0.848, 0.849, 0.851, 0.852, 0.853, 0.854, 0.856, 0.857, 0.858, 0.859,
    0.86,  0.862, 0.863, 0.864, 0.865, 0.866, 0.867, 0.868, 0.869, 0.87,  0.871, 0.873, 0.874,
    0.875, 0.876, 0.877, 0.878, 0.879, 0.88,  0.881, 0.882, 0.883, 0.883, 0.884, 0.885, 0.886,
    0.887, 0.888, 0.889, 0.89,  0.891, 0.892, 0.893, 0.893, 0.894, 0.895, 0.896, 0.897, 0.898,
    0.899, 0.899, 0.9,   0.901, 0.902, 0.903, 0.903, 0.904, 0.905, 0.906, 0.907, 0.907, 0.908,
    0.909, 0.91,  0.91,  0.911, 0.912, 0.912, 0.913, 0.914, 0.915, 0.915, 0.916, 0.917, 0.917,
    0.918, 0.919, 0.919, 0.92,  0.921, 0.921, 0.922, 0.923, 0.923, 0.924, 0.925, 0.925, 0.926,
    0.926, 0.927, 0.928, 0.928, 0.929, 0.929, 0.93,  0.931, 0.931, 0.932, 0.932, 0.933, 0.934,
    0.934, 0.935, 0.935, 0.936, 0.936, 0.937, 0.937, 0.938, 0.938, 0.939, 0.94,  0.94,  0.941,
    0.941, 0.942, 0.942, 0.943, 0.943, 0.944, 0.944, 0.945, 0.945, 0.946, 0.946, 0.947, 0.947,
    0.947, 0.948, 0.948, 0.949, 0.949, 0.95,  0.95,  0.951, 0.951, 0.952, 0.952, 0.952, 0.953,
    0.953, 0.954, 0.954, 0.955, 0.955, 0.955, 0.956, 0.956, 0.957, 0.957, 0.957, 0.958, 0.958,
    0.959, 0.959, 0.959, 0.96,  0.96,  0.961, 0.961, 0.961, 0.962, 0.962, 0.962, 0.963, 0.963,
    0.964, 0.964, 0.964, 0.965, 0.965, 0.965, 0.966, 0.966, 0.966, 0.967, 0.967, 0.967, 0.968,
    0.968, 0.968, 0.969, 0.969, 0.969, 0.97,  0.97,  0.97,  0.971, 0.971, 0.971, 0.971, 0.972,
    0.972, 0.972, 0.973, 0.973, 0.973, 0.974, 0.974, 0.974, 0.974, 0.975, 0.975, 0.975, 0.976,
    0.976, 0.976, 0.976, 0.977, 0.977, 0.977, 0.977, 0.978, 0.978, 0.978, 0.978, 0.979, 0.979,
    0.979, 0.979, 0.98,  0.98,  0.98,  0.98,  0.981, 0.981, 0.981, 0.981, 0.982, 0.982, 0.982,
    0.982, 0.982, 0.983, 0.983, 0.983, 0.983, 0.984, 0.984, 0.984, 0.984, 0.984, 0.985, 0.985,
    0.985, 0.985, 0.985, 0.986, 0.986, 0.986, 0.986, 0.986, 0.987, 0.987, 0.987, 0.987, 0.987,
    0.987, 0.988, 0.988, 0.988, 0.988, 0.988, 0.988, 0.989, 0.989, 0.989, 0.989, 0.989, 0.989,
    0.99,  0.99,  0.99,  0.99,  0.99,  0.99,  0.991, 0.991, 0.991, 0.991, 0.991, 0.991, 0.991,
    0.992, 0.992, 0.992, 0.992, 0.992, 0.992, 0.992, 0.993, 0.993, 0.993, 0.993, 0.993, 0.993,
    0.993, 0.993, 0.994, 0.994, 0.994, 0.994, 0.994, 0.994, 0.994, 0.994, 0.995, 0.995, 0.995,
    0.995, 0.995, 0.995, 0.995, 0.995, 0.995, 0.995, 0.996, 0.996, 0.996, 0.996, 0.996, 0.996,
    0.996, 0.996, 0.996, 0.996, 0.996, 0.997, 0.997, 0.997, 0.997, 0.997, 0.997, 0.997, 0.997,
    0.997, 0.997, 0.997, 0.997, 0.998, 0.998, 0.998, 0.998, 0.998, 0.998, 0.998, 0.998, 0.998,
    0.998, 0.998, 0.998, 0.998, 0.998, 0.998, 0.998, 0.999, 0.999, 0.999, 0.999, 0.999, 0.999,
    0.999, 0.999, 0.999, 0.999, 0.999, 0.999, 0.999, 0.999, 0.999, 0.999, 0.999, 0.999, 0.999,
    0.999, 0.999, 0.999, 0.999, 0.999, 1.0,   1.0,   1.0,   1.0,   1.0,   1.0,   1.0,   1.0,
    1.0,   1.0,   1.0,   1.0,   1.0,   1.0,   1.0,   1.0,   1.0,   1.0,   1.0,   1.0,   1.0,
    1.0,   1.0,   1.0,   1.0,   1.0,   1.0,   1.0,   1.0,   1.0,   1.0,   1.0,   1.0};

void SetWorldSeed(uint64_t seed) {
    g_worldSeed = seed;
}


// #include "texture_loader.h"

class PerlinNoise;

//================================================================
//
//================================================================
Chunk::Chunk(int a, int b) : cx(a), cz(b) {
    blocks.fill(BlockID::AIR);
    chunkOffset = glm::vec3(cx * CHUNK_WIDTH, 0, cz * CHUNK_DEPTH);
}

//================================================================
//
//================================================================
Chunk::~Chunk() {
    if (Solid.VAO != 0) {
        glDeleteVertexArrays(1, &Solid.VAO);
    }
    if (Solid.VBO != 0) {
        glDeleteBuffers(1, &Solid.VBO);
    }

    if (Water.VAO != 0) {
        glDeleteVertexArrays(1, &Water.VAO);
    }
    if (Water.VBO != 0) {
        glDeleteBuffers(1, &Water.VBO);
    }
}

//================================================================
//
//================================================================
Structure::Structure(const std::string& path, int width, int height, int depth)
    : width(width), height(height), depth(depth), size(width * height * depth) {
    // Read structure from a binary file
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Failed to open Structure file: " + path + "\n");
    }


    data = static_cast<uint8_t*>(malloc(sizeof(uint8_t) * size));
    if (data == nullptr) {
        throw std::bad_alloc();
    }

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            for (int z = 0; z < depth; ++z) {
                char byte;
                file.read(&byte, 1);
                if (!file) {
                    free(data);
                    data = nullptr;
                    throw std::runtime_error("Unexpected end of structure file\n");
                }

                // Map 3D index into 1D contiguous memory
                data[(x * height * depth) + ((height - 1 - y) * depth) + z] =
                    static_cast<uint8_t>(byte);
            }
        }
    }
}

//================================================================
//
//================================================================
uint8_t& Structure::At(int x, int y, int z) {
    return data[(x * height * depth) + (y * depth) + z];
}

//================================================================
//
//================================================================
const uint8_t& Structure::At(int x, int y, int z) const {
    return data[(x * height * depth) + (y * depth) + z];
}

//================================================================
//
//================================================================
BlockID Chunk::At(int x, int y, int z) const {
    return blocks[(x * CHUNK_HEIGHT * CHUNK_DEPTH) + (y * CHUNK_DEPTH) + z];
}

//================================================================
//
//================================================================
void Chunk::Set(int x, int y, int z, BlockID src) {
    blocks[(x * CHUNK_HEIGHT * CHUNK_DEPTH) + (y * CHUNK_DEPTH) + z] = src;
}

size_t Chunk::GetIndex(int x, int y, int z) const {
    return (x * CHUNK_HEIGHT * CHUNK_DEPTH) + (y * CHUNK_DEPTH) + z;
}

//================================================================
//
//================================================================
Structure::~Structure() {
    free(data);
}

//================================================================
//
//================================================================
void PlaceTreeC(World& w, const Structure& tree, int worldX, int worldY, int worldZ) {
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

                if (wy < 0 || wy >= CHUNK_HEIGHT) {
                    continue;
                }

                int cx;
                int cz;
                ChunkPos((float)wx, (float)wz, cx, cz);

                uint64_t key = ChunkKey(cx, cz);

                auto it = w.Chunks.find(key);

                if (it == w.Chunks.end()) {
                    w.CreateChunk(cx, cz);
                    it = w.Chunks.find(key);
                }

                Chunk* chunk = &it->second;

                int lx = wx - (cx * CHUNK_WIDTH);
                int lz = wz - (cz * CHUNK_DEPTH);

                if (lx < 0 || lx >= CHUNK_WIDTH || lz < 0 || lz >= CHUNK_DEPTH) {
                    continue;
                }

                chunk->Set(lx, wy, lz, block);
                chunk->dirty = true;
            }
        }
    }
}

//================================================================
//
//================================================================
uint8_t Chunk::CalculateHeight(
    PerlinNoise& perlin, int localX, int localZ, int& worldX, int& worldZ, bool& tree) {
    worldX = localX + (cx * CHUNK_WIDTH);
    worldZ = localZ + (cz * CHUNK_DEPTH);
    const float continent = perlin.FBM({.x = (float)worldX, .y = (float)worldZ},
                                       CONTINENT_OCTAVES,
                                       CONTINENT_LACUNARITY,
                                       CONTINENT_GAIN,
                                       CONTINENT_SCALE);

    const float hills =
        perlin.GenNoise({.x = (float)worldX, .y = (float)worldZ}, HILLS_SCALE, HILLS_AMPLITUDE);

    const float forest =
        perlin.GenNoise({.x = (float)worldX, .y = (float)worldZ}, FOREST_SCALE, FOREST_AMPLITUDE);

    const int treeOffset =
        (int)std::round((4 * (perlin.GenNoise({.x = (float)worldX, .y = (float)worldZ},
                                              TREE_NOISE_SCALE,
                                              TREE_NOISE_AMPLITUDE))) -
                        TREE_OFFSET_BIAS);


    tree = ((worldZ - treeOffset) % TREE_GRID_SPACING == 0) &&
           ((worldX - treeOffset) % TREE_GRID_SPACING == 0) && (forest > FOREST_THRESHOLD);


    const auto hillsIndex =
        std::min(static_cast<std::size_t>(hills * specialFunc.size()), specialFunc.size() - 1);
    const float vhills = specialFunc[hillsIndex];

    float vcontinent =
        (CONTINENT_BLEND_WEIGHT * continent) +
        (TERRAIN_DETAIL_BLEND_WEIGHT *
         specialFunc[std::min(specialFunc.size() - 1, (size_t)(continent * specialFunc.size()))]);


    const float details = perlin.FBM({.x = (float)worldX, .y = (float)worldZ},
                                     TERRAIN_DETAIL_OCTAVES,
                                     TERRAIN_DETAIL_LACUNARITY,
                                     TERRAIN_DETAIL_GAIN,
                                     TERRAIN_DETAIL_SCALE);


    uint8_t height = (6 * details) + (CONTINENT_HEIGHT_WEIGHT * vcontinent) + BASE_TERRAIN_HEIGHT;
    if (height > waterLevel + HILLS_HEIGHT_THRESHOLD) {
        height += static_cast<uint8_t>(vhills * HILLS_HEIGHT_WEIGHT);
    }
    return height;
}

//================================================================
//
//================================================================
void Chunk::GenerateTerrain(World& world, const Structure& tree) {
    PerlinNoise perlin(g_worldSeed);

    for (int localZ = 0; localZ < CHUNK_DEPTH; localZ++) {
        for (int localX = 0; localX < CHUNK_WIDTH; localX++) {
            int worldX;
            int worldZ;
            bool tree_exist;
            const uint8_t height =
                CalculateHeight(perlin, localX, localZ, worldX, worldZ, tree_exist);

            // fiil with stone
            {
                int localY = height;
                auto* block = blocks.data() + GetIndex(localX, localY, localZ);

                while (localY >= 0) {
                    *block = BlockID::STONE;
                    block -= CHUNK_DEPTH;
                    localY--;
                }
            }
            // fill with water
            {
                int localY = waterLevel;
                auto* block = blocks.data() + GetIndex(localX, localY, localZ);

                while (localY > height) {
                    *block = BlockID::WATER;
                    block -= CHUNK_DEPTH;
                    localY--;
                }
            }


            if (height > waterLevel) {
                // fill with dirt
                {
                    int localY = height + 3;
                    auto* block = blocks.data() + GetIndex(localX, localY, localZ);

                    while (localY >= height) {
                        *block = BlockID::DIRT;
                        block -= CHUNK_DEPTH;
                        localY--;
                    }
                }
                // put a layer of grass
                Set(localX, height + 4, localZ, BlockID::GRASS);

                if (tree_exist) {
                    PlaceTreeC(world, tree, worldX, height + 5, worldZ);
                }
            } else {
                int localY = height + 4;

                auto* block = blocks.data() + GetIndex(localX, localY, localZ);
                while (localY >= height) {
                    *block = (localY > beachLevel) ? BlockID::SAND : BlockID::GRAVEL;

                    block -= CHUNK_DEPTH;
                    localY--;
                }
            }
        }
    }
    data = true;
}

//================================================================
//
//================================================================
void Chunk::DrawChunk() {
    if (Solid.VAO == 0 || Solid.vertexCount == 0) {
        return;
    }

    glBindVertexArray(Solid.VAO);
    glDrawArrays(GL_TRIANGLES, 0, Solid.vertexCount);
    glBindVertexArray(0);
}

//================================================================
//
//================================================================
void Chunk::DrawWater() {
    if (Water.VAO == 0 || Water.vertexCount == 0) {
        return;
    }

    glBindVertexArray(Water.VAO);
    glDrawArrays(GL_TRIANGLES, 0, Water.vertexCount);
    glBindVertexArray(0);
}
