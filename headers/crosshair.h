
#pragma once
#include <GL/glew.h>
#include <string>
class Crosshair {
public:


    Crosshair();
    void Draw(GLuint shaderProgram, int screenWidth, int screenHeight);
    ~Crosshair();

private:
    GLuint VAO, VBO;
};
