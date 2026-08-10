#include "blockoutline.h"

#include <array>

BlockOutline::BlockOutline() {
    const float offset = 0.001F;  // slightly bigger than block

    const std::array<std::array<float, 3>, 8> vertices = {{
        {0.0F - offset, 0.0F - offset, 0.0F - offset},
        {1.0F + offset, 0.0F - offset, 0.0F - offset},
        {1.0F + offset, 1.0F + offset, 0.0F - offset},
        {0.0F - offset, 1.0F + offset, 0.0F - offset},
        {0.0F - offset, 0.0F - offset, 1.0F + offset},
        {1.0F + offset, 0.0F - offset, 1.0F + offset},
        {1.0F + offset, 1.0F + offset, 1.0F + offset},
        {0.0F - offset, 1.0F + offset, 1.0F + offset},
    }};

    const std::array<uint8_t, 24> indices = {
        0, 1, 1, 2, 2, 3, 3, 0,  // bottom/top edges
        4, 5, 5, 6, 6, 7, 7, 4,  // top edges
        0, 4, 1, 5, 2, 6, 3, 7   // vertical edges
    };

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices.data(),
                 GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices.data(),
                 GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float),
                          (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

void BlockOutline::Draw(GLuint shaderProgram, glm::vec3 position,
                        glm::mat4 view, glm::mat4 proj) {
    glUseProgram(shaderProgram);
    glm::mat4 model = glm::translate(glm::mat4(1.0F), position);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1,
                       GL_FALSE, &model[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE,
                       &view[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1,
                       GL_FALSE, &proj[0][0]);

    glBindVertexArray(VAO);
    constexpr GLsizei vertexCount = 24;
    glDrawElements(GL_LINES, vertexCount, GL_UNSIGNED_BYTE, nullptr);
    glBindVertexArray(0);
}

BlockOutline::~BlockOutline() {
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteVertexArrays(1, &VAO);
}
