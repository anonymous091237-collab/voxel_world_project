#include "blockoutline.h"


BlockOutline::BlockOutline() {
    float offset = 0.001f; // slightly bigger than block

    float vertices[8][3] = {
        {0.0f - offset, 0.0f - offset, 0.0f - offset},
        {1.0f + offset, 0.0f - offset, 0.0f - offset},
        {1.0f + offset, 1.0f + offset, 0.0f - offset},
        {0.0f - offset, 1.0f + offset, 0.0f - offset},
        {0.0f - offset, 0.0f - offset, 1.0f + offset},
        {1.0f + offset, 0.0f - offset, 1.0f + offset},
        {1.0f + offset, 1.0f + offset, 1.0f + offset},
        {0.0f - offset, 1.0f + offset, 1.0f + offset},
    };

    unsigned int indices[24] = {
        0,1, 1,2, 2,3, 3,0, // bottom/top edges
        4,5, 5,6, 6,7, 7,4, // top edges
        0,4, 1,5, 2,6, 3,7  // vertical edges
    };

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

void BlockOutline::Draw(GLuint shaderProgram, glm::vec3 position, glm::mat4 view, glm::mat4 proj) {
    glUseProgram(shaderProgram);
    glLineWidth(2.0f);
    glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, &model[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, &view[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, &proj[0][0]);

    glBindVertexArray(VAO);
    glDrawElements(GL_LINES, 24, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

BlockOutline::~BlockOutline() {
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteVertexArrays(1, &VAO);
}
