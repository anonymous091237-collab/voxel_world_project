#pragma once
#include "camera.h"
#include <iostream>



uint8_t GetBlock(World& world, glm::vec3 blockPos);
enum {
    SPACE_key = 44,
    W_key = 26,
    A_key = 4,
    S_key = 22,
    D_key = 7,
    LSHIFT_key = 225,
    LCTRL_key = 224
};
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
    //glm::vec3 viewOffset = glm::vec3(0.0f); // Add this to your Camera Position in your render loop
    
    bool bodyCollision,HeadCollision,FeetCollision,inWAter;
    // Constructor
    Player();
    // Movement
    //void jump();
    // Update player position per tick
    //void update(World& world, bool inputSneak);
    // update it per deltatime (smoother)


    //void addVelocity(glm::vec3 direction, float speed);
    

    void SetPosition(const uint8_t* currentKeyStates);

    void updateCollisionPoints();

    bool checkFeetCollision();
    bool checkHeadCollision();
    bool checkHorizontalCollision();
    bool isInWater();







    // Internal helpers
    void applyGravityFriction();
    //void moveHorizontal(World& world, float moveX, float moveZ);

    //bool isFalling(World& world);
    //void  Player::checkcollisons() ;



    World *world_ptr = nullptr;


    // Helper for rendering
    glm::vec3 getRenderPosition() const {
    glm::vec3 p = eyes.Position ;//+ viewOffset;
    return p;// glm::floor(p * 8192.0f) / 8192.0f;
    }

   // glm::vec3 getRenderPosition() const { return eyes.Position + viewOffset; }
};