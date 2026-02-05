
#pragma once

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

struct BlockOutline {
    GLuint VAO, VBO, EBO;

    BlockOutline();
    void Draw(GLuint shaderProgram, glm::vec3 position, glm::mat4 view, glm::mat4 proj);
    ~BlockOutline();
};
