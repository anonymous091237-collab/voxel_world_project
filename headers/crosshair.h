
#pragma once
#include <GL/glew.h>
#include <string>
class Crosshair {
public:
    explicit Crosshair(float sizePx = 10.0f);
    void Draw(GLuint shaderProgram, int screenWidth, int screenHeight);
    ~Crosshair();

private:
    GLuint VAO, VBO;
};
