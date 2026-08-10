#include "app.h"

void App::DrawText(const std::string& text,
                   glm::ivec2 position,
                   const std::string& color,
                   float scale) {
    DrawString(

        text,
        position.x,
        position.y,
        scale,
        color,
        textVAO,
        textVBO,
        atlasTex,
        textShader,
        SCR_WIDTH,
        SCR_HEIGHT);
}

void App::UpdateChunkMeshes() {
    int MaxUpdates = 3;
    int i = 0;

    meshUpdatesThisFrame = 0;

    for (auto& pair : myWorld->Chunks) {
        Chunk& chunk = pair.second;
        // LOD = ComputeLOD(*pos,chunk.cx,chunk.cz);

        if (i < MaxUpdates) {
            if ((chunk.dirty && chunk.data)) {
                i++;
                meshUpdatesThisFrame++;
                // chunk.currentLOD = LOD;
                chunk.UpdateMeshWithAO(myWorld->Chunks);  //, *pos);
                chunk.dirty = false;
                // myWorld->UpdateSuperChunkMesh(chunk.cx, chunk.cz);

            } else if (!chunk.data) {
                chunk.GenerateTerrain(*myWorld, *oakTree);
                myWorld->notifyNeighbors(chunk.pos);
                chunk.data = true;
            }
        }
    }
}

void App::DrawWorldSolid() {
    for (auto& pair : myWorld->Chunks) {
        pair.second.DrawChunk();
    }
    glBindVertexArray(0);
}

void App::DrawWorldWater() {
    for (auto& pair : myWorld->Chunks) {
        pair.second.DrawWater();
    }
    glBindVertexArray(0);
}
