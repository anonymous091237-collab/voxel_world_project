#pragma once

#include <cstdint>
#include <iostream>


const int CHUNK_WIDTH = 16;
const int CHUNK_DEPTH = 16;
const int CHUNK_HEIGHT = 256;

const float INV_CHUNK_WIDTH = 1.0F / CHUNK_WIDTH;
const float INV_CHUNK_DEPTH = 1.0F / CHUNK_DEPTH;

const int waterLevel = 73;
const int beachLevel = waterLevel - 11;

enum class BlockID : uint8_t { AIR, GRASS, DIRT, STONE, GRAVEL, LEAVES, LOG, WATER, SAND };

// Continent noise
constexpr int CONTINENT_OCTAVES = 4;
constexpr float CONTINENT_LACUNARITY = 2.5F;
constexpr float CONTINENT_GAIN = 0.4F;
constexpr int CONTINENT_SCALE = 512;

// Forest noise
constexpr int FOREST_SCALE = 128;
constexpr int FOREST_AMPLITUDE = 2;
constexpr float FOREST_THRESHOLD = 0.8F;

// Tree placement noise
constexpr int TREE_OFFSET_SCALE = 4;
constexpr int TREE_OFFSET_BIAS = 2;
constexpr int TREE_GRID_SPACING = 4;
constexpr int TREE_NOISE_SCALE = 20;
constexpr int TREE_NOISE_AMPLITUDE = 2;

// Hills noise
constexpr int HILLS_SCALE = 256;
constexpr int HILLS_AMPLITUDE = 3;

// Terrain detail noise
constexpr int TERRAIN_DETAIL_OCTAVES = 4;
constexpr float TERRAIN_DETAIL_LACUNARITY = 2.5F;
constexpr float TERRAIN_DETAIL_GAIN = 0.5F;
constexpr int TERRAIN_DETAIL_SCALE = 76;

// Height calculation
constexpr float DETAIL_HEIGHT_WEIGHT = 6.0F;
constexpr float CONTINENT_HEIGHT_WEIGHT = 80.0F;
constexpr int BASE_TERRAIN_HEIGHT = 30;

// Hills
constexpr int HILLS_HEIGHT_THRESHOLD = 10;
constexpr float HILLS_HEIGHT_WEIGHT = 24.0F;

// wheights

constexpr float CONTINENT_BLEND_WEIGHT = 0.5F;
constexpr float TERRAIN_DETAIL_BLEND_WEIGHT = 0.4F;

//================================================================
// integer vector
//================================================================
struct ivecXZ {
    int32_t x;
    int32_t z;
};

struct fvecXZ {
    float x;
    float z;
};

ivecXZ ChunkPos(float x, float z);
ivecXZ LocalPos(fvecXZ pos);
uint64_t ChunkKey(ivecXZ chunk_pos);
ivecXZ NotChunkKey(uint64_t key);
