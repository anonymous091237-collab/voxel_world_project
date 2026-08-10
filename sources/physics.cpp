#include "physics.h"

#include <algorithm>
#include <cmath>

#include "common.hpp"
#include "input_manager.h"
#include "json.hpp"
#include "world_gen.h"


using json = nlohmann::json;

// Gives the type of block at specific position
BlockID GetBlock(World& world, glm::vec3 blockPos) {
    int y = floor(blockPos.y);
    if (y < 0 || y >= CHUNK_HEIGHT) {
        return BlockID::AIR;
    }

    const ivecXZ chunkPos = ChunkPos(blockPos.x, blockPos.z);


    const uint64_t key = ChunkKey(chunkPos);


    if (!world.Chunks.contains(key)) {
        return BlockID::AIR;
    }

    const ivecXZ localPos = LocalPos(fvecXZ{.x = blockPos.x, .z = blockPos.z});
    return world.Chunks[key].At(localPos.x, y, localPos.z);
}

// Initialise player
Player::Player() : velocity(0.0f), onGround(false) {
    std::ifstream f("data/player.json");
    json data = json::parse(f);
    if (!f.is_open())
        std::runtime_error("Could not open the file!");

    WALK_ACCEL = data["WALK_ACCEL"];
    AIR_ACCEL = data["AIR_ACCEL"];
    FRICTION_GROUND = data["FRICTION_GROUND"];
    FRICTION_AIR = data["FRICTION_AIR"];
    SNEAK_SPEED_FACTOR = data["SNEAK_SPEED_FACTOR"];
    BOB_FREQUENCY = data["BOB_FREQUENCY"];
    BOB_AMPLITUDE = data["BOB_AMPLITUDE"];
    TICK_SPEED = data["TICK_SPEED"];
    TICK = 1.0f / TICK_SPEED;
    GRAVITY = data["GRAVITY"];

    // calculates velocity for the amount of blocks able to jump
    jumpStrength = sqrt(2 * GRAVITY * data["jumpStrength"].get<float>());

    glm::vec3 pos(data["POSITION"][0], data["POSITION"][1], data["POSITION"][2]);

    eyes = Camera(pos);
    PreviousTickPosition = CurrentTickPosition = pos;
}

void Player::applyGravityFriction() {
    // Apply Gravity
    velocity.y -= GRAVITY * TICK;
    if (velocity.y < -78.4f)
        velocity.y = -78.4f;  // Max falling speed

    // Apply Friction (physics class turned out to be useful)
    float friction = onGround ? FRICTION_GROUND : FRICTION_AIR;

    velocity.x = velocity.x * (1.0f / (1.0f + (friction * TICK)));
    velocity.z = velocity.z * (1.0f / (1.0f + (friction * TICK)));
}

void Player::updateCollisionPoints() {
    StartX = floor(CurrentTickPosition.x - WIDTH * 0.5);
    StartZ = floor(CurrentTickPosition.z - WIDTH * 0.5);
    StartY = floor(CurrentTickPosition.y - eyesHeight);

    EndX = ceil(CurrentTickPosition.x + WIDTH * 0.5);
    EndZ = ceil(CurrentTickPosition.z + WIDTH * 0.5);
    EndY = floor(CurrentTickPosition.y + HEIGHT - eyesHeight);
}

bool Player::isInWater() {
    BlockID Block;

    for (int x = StartX; x < EndX; x++)
        for (int y = StartY; y < EndY; y++)
            for (int z = StartZ; z < EndZ; z++) {
                Block = GetBlock(*world_ptr, {x, y, z});
                if (Block == BlockID::WATER) {
                    return true;
                }
            }

    return false;
}

bool Player::checkFeetCollision() {
    BlockID Block;

    for (int x = StartX; x < EndX; x++)
        for (int z = StartZ; z < EndZ; z++) {
            Block = GetBlock(*world_ptr, {x, StartY, z});
            if (Block != BlockID::AIR && Block != BlockID::WATER) {
                return true;
            }
        }
    return false;
}

bool Player::checkHeadCollision() {
    BlockID Block;

    for (int x = StartX; x < EndX; x++)
        for (int z = StartZ; z < EndZ; z++) {
            Block = GetBlock(*world_ptr, {x, EndY, z});
            if (Block != BlockID::AIR && Block != BlockID::WATER) {
                return true;
            }
        }
    return false;
}

bool Player::checkHorizontalCollision() {
    BlockID Block;

    for (int x = StartX; x < EndX; x++)
        for (int y = StartY; y < EndY; y++)
            for (int z = StartZ; z < EndZ; z++) {
                Block = GetBlock(*world_ptr, {x, y, z});
                if (Block != BlockID::AIR && Block != BlockID::WATER) {
                    return true;
                }
            }

    return false;
}

void Player::SetPosition(const InputManager& inputManager) {
    glm::vec3 moveDir(0.0f);
    glm::vec3 forward = glm::normalize(glm::vec3(eyes.Front.x, 0.0f, eyes.Front.z));
    glm::vec3 right = glm::normalize(glm::vec3(eyes.Right.x, 0.0f, eyes.Right.z));

    if (inputManager.IsActionHeld(Action::MoveForward))
        moveDir += forward;
    if (inputManager.IsActionHeld(Action::MoveBackward))
        moveDir -= forward;
    if (inputManager.IsActionHeld(Action::MoveLeft))
        moveDir -= right;
    if (inputManager.IsActionHeld(Action::MoveRight))
        moveDir += right;

    if (glm::length(moveDir) > 0)
        moveDir = glm::normalize(moveDir);

    updateCollisionPoints();
    // ---- Constants ----
    const float speed = 6.0f;
    const float accel = onGround ? WALK_ACCEL : AIR_ACCEL;
    const float friction = onGround ? FRICTION_GROUND : FRICTION_AIR;

    // ---- Horizontal Movement ----
    velocity.x += moveDir.x * accel * TICK;
    velocity.z += moveDir.z * accel * TICK;

    // Friction (damping)
    velocity.x *= 1.0f / (1.0f + friction * TICK);
    velocity.z *= 1.0f / (1.0f + friction * TICK);

    // ---- Vertical Movement ----
    if (!onGround)
        velocity.y -= GRAVITY * TICK;

    // Jump (edge-triggered recommended)
    if (onGround && inputManager.IsActionHeld(Action::Jump) && !checkHeadCollision())
        velocity.y = jumpStrength;

    // Terminal velocity clamp
    velocity.y = glm::max(velocity.y, -78.4f);

    // ---- Integrate Movement ----
    PreviousTickPosition = CurrentTickPosition;
    glm::vec3 moveAmount = velocity * TICK;

    // ---- X Axis ----
    CurrentTickPosition.x += moveAmount.x;
    updateCollisionPoints();
    if (checkHorizontalCollision()) {
        CurrentTickPosition.x = PreviousTickPosition.x;
        velocity.x = 0;
    }

    // ---- Z Axis ----
    CurrentTickPosition.z += moveAmount.z;
    updateCollisionPoints();
    if (checkHorizontalCollision()) {
        CurrentTickPosition.z = PreviousTickPosition.z;
        velocity.z = 0;
    }

    // ---- Y Axis ----
    onGround = false;
    for (size_t i = 0; i < 10; i++) {
        CurrentTickPosition.y += moveAmount.y * 0.1;
        updateCollisionPoints();

        // Ground collision

        if (velocity.y < 0 && checkFeetCollision()) {
            CurrentTickPosition.y = floor(CurrentTickPosition.y - eyesHeight) + eyesHeight + 1.001;
            velocity.y = 0;
            onGround = true;
            break;
        }

        // Ceiling collision
        if (velocity.y > 0 && checkHeadCollision()) {
            CurrentTickPosition.y = PreviousTickPosition.y;
            velocity.y = 0;
            break;
        }
    }

    /*
        float originalX = CurrentTickPosition.x;
        CurrentTickPosition.x += velocity.x * TICK;
        updateCollisionPoints();

        if (checkHorizontalCollision()) {
            CurrentTickPosition.x = originalX;
            velocity.x = 0;
            updateCollisionPoints();
        }


        float originalZ = CurrentTickPosition.z;
        CurrentTickPosition.z += velocity.z * TICK;
        updateCollisionPoints();

        if (checkHorizontalCollision()) {
            CurrentTickPosition.z = originalZ;
            velocity.z = 0;
            updateCollisionPoints();
        }




        float originalY = CurrentTickPosition.y;
        CurrentTickPosition.y += velocity.y * TICK;
        updateCollisionPoints();

        // Check specific Y collisions
        if (velocity.y > 0) { // Moving Up
            if (checkHeadCollision()) {
                CurrentTickPosition.y = originalY;
                velocity.y = 0;
            }
        } else if (velocity.y < 0) { // Moving Down
            if (checkFeetCollision()) {

                CurrentTickPosition.y = originalY;
                velocity.y = 0;

            }
        }
    */
}