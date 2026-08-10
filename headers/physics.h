#pragma once
#include <iostream>

#include "camera.h"
#include "common.hpp"

class InputManager;  // forward declaration

BlockID GetBlock(World& world, glm::vec3 blockPos);

// Anything and everything related to the player experience
class Player {
   public:
    // Movement parameters
    float WALK_ACCEL;
    float AIR_ACCEL;
    float FRICTION_GROUND;
    float FRICTION_AIR;
    float SNEAK_SPEED_FACTOR;
    float BOB_FREQUENCY;
    float BOB_AMPLITUDE;
    float TICK_SPEED;
    float TICK;

    // Player dimensions
    float HEIGHT = 1.8f;
    float WIDTH = 0.75f;
    float eyesHeight = 1.575f;

    // Physics
    float GRAVITY;
    float jumpStrength;

    // Collision points
    int StartX;
    int StartZ;
    int StartY;

    int EndX;
    int EndZ;
    int EndY;


    // This tells us how you view the world :)
    Camera eyes;
    // We use these two variable to smooth out movement
    // Because it's tick based
    glm::vec3 PreviousTickPosition;
    glm::vec3 CurrentTickPosition;
    // Physics stuff
    glm::vec3 velocity;
    bool isSneaking = false;
    bool onGround = false;
    float walkBobTimer = 0.0f;

    bool bodyCollision, HeadCollision, FeetCollision, inWAter;

    Player();


    void SetPosition(const InputManager& inputManager);

    void updateCollisionPoints();

    bool checkFeetCollision();
    bool checkHeadCollision();
    bool checkHorizontalCollision();
    bool isInWater();


    // Internal helpers
    void applyGravityFriction();
    // void moveHorizontal(World& world, float moveX, float moveZ);

    // bool isFalling(World& world);
    // void  Player::checkcollisons() ;


    World* world_ptr = nullptr;

    // Helper for rendering
    glm::vec3 getRenderPosition() const {
        glm::vec3 p = eyes.Position;  //+ viewOffset;
        return p;                     // glm::floor(p * 8192.0f) / 8192.0f;
    }
};