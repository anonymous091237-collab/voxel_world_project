#pragma once

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <array> // Added for std::array

class World;

uint64_t chunkKey(int32_t x, int32_t z);
enum Camera_Movement { FORWARD, BACKWARD, LEFT, RIGHT, UP, DOWN };

// New: Helper struct for Frustum Culling
struct Plane {
    float a, b, c, d;
    void Normalize();
    float DistanceToPoint(float x, float y, float z) const;
};

class Camera {
public:
    glm::vec3 Position;
    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;
    glm::vec3 WorldUp;

    float Yaw;
    float Pitch;
    float MovementSpeed;
    float MouseSensitivity;
    float FOV;

    Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 3.0f), glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f), float yaw = -90.0f, float pitch = 0.0f);

    glm::mat4 GetViewMatrix() {
        return glm::lookAt(Position, Position + Front, Up);
    }


    void ProcessMouseMovement(float xoffset, float yoffset, bool constrainPitch = true);
    
    // Raycasting
    glm::vec3 facingBlockPos;
    bool isFacingBlock;
    void BlockFacing(World& world, float maxDistance = 8.0f);

    // Frustum Culling
    // Call this in your render loop, passing your current Projection Matrix
    void UpdateFrustum(const glm::mat4& projMatrix); 
    bool ChunkInFOV(int cx, int cz);

    // You can keep this if you use it for other logic, or remove it
    bool PointInFOV(float px, float py, float pz);

private:
    void updateCameraVectors();
    std::array<Plane, 6> m_frustumPlanes; // Stores the 6 planes of the camera view
};