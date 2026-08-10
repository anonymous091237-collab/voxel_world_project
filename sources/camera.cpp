#include "camera.h"

#include <algorithm>
#include <cmath>

#include "common.hpp"
#include "world_gen.h"

// --- Plane Implementation ---
void Plane::Normalize() {
    const float mag = std::sqrt((a * a) + (b * b) + (c * c));
    a /= mag;
    b /= mag;
    c /= mag;
    d /= mag;
}

float Plane::DistanceToPoint(float x, float y, float z) const {
    return ((a * x) + (b * y) + (c * z) + d);
}

Camera::Camera(glm::vec3 position, glm::vec3 up, float yaw, float pitch)
    : Front(glm::vec3(0.0F, 0.0F, -1.0F)),
      MovementSpeed(10.0F),
      MouseSensitivity(0.1F),
      FOV(90.0F) {
    Position = position;
    WorldUp = up;
    Yaw = yaw;
    Pitch = pitch;
    updateCameraVectors();
}

void Camera::ProcessMouseMovement(float xoffset, float yoffset, bool constrainPitch) {
    xoffset *= MouseSensitivity;
    yoffset *= MouseSensitivity;

    Yaw += xoffset;
    Pitch -= yoffset;
    const auto maxPitch = 89.0F;
    if (constrainPitch) {
        Pitch = std::min(Pitch, maxPitch);
        Pitch = std::max(Pitch, -maxPitch);
    }
    updateCameraVectors();
}

void Camera::updateCameraVectors() {
    glm::vec3 front;
    front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
    front.y = sin(glm::radians(Pitch));
    front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
    Front = glm::normalize(front);
    Right = glm::normalize(glm::cross(Front, WorldUp));
    Up = glm::normalize(glm::cross(Right, Front));
}

void Camera::BlockFacing(World& world, float maxDistance) {
    isFacingBlock = false;
    facingBlockPos = glm::vec3(0.0F);

    int bx = (int)floor(Position.x);
    int by = (int)floor(Position.y);
    int bz = (int)floor(Position.z);

    int stepX = (Front.x > 0) ? 1 : -1;
    int stepY = (Front.y > 0) ? 1 : -1;
    int stepZ = (Front.z > 0) ? 1 : -1;

    float tDeltaX = (Front.x != 0.0F) ? abs(1.0F / Front.x) : 1e30f;
    float tDeltaY = (Front.y != 0.0F) ? abs(1.0F / Front.y) : 1e30f;
    float tDeltaZ = (Front.z != 0.0F) ? abs(1.0F / Front.z) : 1e30f;

    float tMaxX = (Front.x > 0) ? (floor(Position.x + 1.0F) - Position.x) * tDeltaX
                                : (Position.x - floor(Position.x)) * tDeltaX;
    float tMaxY = (Front.y > 0) ? (floor(Position.y + 1.0F) - Position.y) * tDeltaY
                                : (Position.y - floor(Position.y)) * tDeltaY;
    float tMaxZ = (Front.z > 0) ? (floor(Position.z + 1.0F) - Position.z) * tDeltaZ
                                : (Position.z - floor(Position.z)) * tDeltaZ;

    float t = 0.0F;

    while (t < maxDistance) {
        if (by >= 0 && by < CHUNK_HEIGHT) {
            const ivecXZ chunkPos = ChunkPos(bx, bz);
            const uint64_t key = ChunkKey(chunkPos);

            auto it = world.Chunks.find(key);
            if (it != world.Chunks.end()) {
                Chunk& c = it->second;


                const ivecXZ localPos = LocalPos(fvecXZ{.x = (float)bx, .z = (float)bz});


                if (c.At(localPos.x, by, localPos.z) != BlockID::AIR &&
                    c.At(localPos.x, by, localPos.z) != BlockID::WATER) {
                    isFacingBlock = true;
                    facingBlockPos = glm::vec3((float)bx, (float)by, (float)bz);
                    return;
                }
            }
        }
        if (tMaxX < tMaxY && tMaxX < tMaxZ) {
            bx += stepX;
            t = tMaxX;
            tMaxX += tDeltaX;
        } else if (tMaxY < tMaxZ) {
            by += stepY;
            t = tMaxY;
            tMaxY += tDeltaY;
        } else {
            bz += stepZ;
            t = tMaxZ;
            tMaxZ += tDeltaZ;
        }
    }
}

// --- New Frustum Culling Logic ---

void Camera::UpdateFrustum(const glm::mat4& projMatrix) {
    // 1. Calculate View-Projection Matrix
    glm::mat4 view = GetViewMatrix();
    glm::mat4 clip = projMatrix * view;

    // Pointer to the matrix data (column-major)
    const float* M = glm::value_ptr(clip);

    // 2. Extract Frustum Planes (Gribb/Hartmann method)
    // Left
    m_frustumPlanes[0].a = M[3] + M[0];
    m_frustumPlanes[0].b = M[7] + M[4];
    m_frustumPlanes[0].c = M[11] + M[8];
    m_frustumPlanes[0].d = M[15] + M[12];

    // Right
    m_frustumPlanes[1].a = M[3] - M[0];
    m_frustumPlanes[1].b = M[7] - M[4];
    m_frustumPlanes[1].c = M[11] - M[8];
    m_frustumPlanes[1].d = M[15] - M[12];

    // Bottom
    m_frustumPlanes[2].a = M[3] + M[1];
    m_frustumPlanes[2].b = M[7] + M[5];
    m_frustumPlanes[2].c = M[11] + M[9];
    m_frustumPlanes[2].d = M[15] + M[13];

    // Top
    m_frustumPlanes[3].a = M[3] - M[1];
    m_frustumPlanes[3].b = M[7] - M[5];
    m_frustumPlanes[3].c = M[11] - M[9];
    m_frustumPlanes[3].d = M[15] - M[13];

    // Near
    m_frustumPlanes[4].a = M[3] + M[2];
    m_frustumPlanes[4].b = M[7] + M[6];
    m_frustumPlanes[4].c = M[11] + M[10];
    m_frustumPlanes[4].d = M[15] + M[14];

    // Far
    m_frustumPlanes[5].a = M[3] - M[2];
    m_frustumPlanes[5].b = M[7] - M[6];
    m_frustumPlanes[5].c = M[11] - M[10];
    m_frustumPlanes[5].d = M[15] - M[14];

    // 3. Normalize them
    for (auto& plane : m_frustumPlanes) {
        plane.Normalize();
    }
}

bool Camera::ChunkInFOV(int cx, int cz) {
    // Define Chunk AABB (Axis-Aligned Bounding Box) in World Space
    float minX = cx * CHUNK_WIDTH;
    float maxX = minX + CHUNK_WIDTH;
    float minY = 0;
    float maxY = CHUNK_HEIGHT;  // Chunk Height
    float minZ = cz * CHUNK_DEPTH;
    float maxZ = minZ + CHUNK_DEPTH;

    // 2. Check box against all 6 planes
    for (const auto& plane : m_frustumPlanes) {
        /*
        "P-Vertex" Optimization:
         Find the corner of the box that is furthest in the direction of the
         plane normal.*/
        float positiveX = (plane.a > 0) ? maxX : minX;
        float positiveY = (plane.b > 0) ? maxY : minY;
        float positiveZ = (plane.c > 0) ? maxZ : minZ;

        // If that "positive" corner is behind the plane, the whole box is
        // invisible.
        if (plane.DistanceToPoint(positiveX, positiveY, positiveZ) < 0) {
            return false;
        }
    }

    return true;
}

bool Camera::PointInFOV(float px, float py, float pz) {
    // Optional: Update this to use planes as well for consistency
    // Simple check: is point inside all planes?
    for (const auto& plane : m_frustumPlanes) {
        if (plane.DistanceToPoint(px, py, pz) < 0) {
            return false;
        }
    }
    return true;
}