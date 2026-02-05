#include "app.h"


void App::DrawText(const std::string& text, glm::ivec2 position,const std::string& color, float scale) {
    DrawString(
        
        text,position.x, position.y, scale,color,
        textVAO, textVBO, atlasTex,
        textShader, SCR_WIDTH, SCR_HEIGHT
    );
}







int App::DrawBlocks() {



    int MaxUpdates = 3;
    int i = 0;

    int nbtriangles = 0;


    
    for (auto& pair : myWorld->Chunks) {
        Chunk &chunk = pair.second;
        //LOD = ComputeLOD(*pos,chunk.cx,chunk.cz);

        if (i < MaxUpdates ){
            if((chunk.dirty && chunk.data)) {

                i++;
                //chunk.currentLOD = LOD;
                chunk.UpdateMeshWithAO(myWorld->Chunks, *pos);
                chunk.dirty = false;
                //myWorld->UpdateSuperChunkMesh(chunk.cx, chunk.cz);
        
            } else if (!chunk.data) {

                chunk.GenerateChunkData(myWorld->Chunks,oakTree);
                myWorld->notifyNeighbors(chunk.cx,chunk.cz);
                chunk.data = true;

            }
        }
    }

    



    //glUniform3fv(glGetUniformLocation(shaderProgram, "chunkOffset"), 1, glm::value_ptr(glm::vec3(0)));



    myWorld->DrawChunks();


    return nbtriangles;
}

