#pragma once
#include <GL/glew.h>

#include <array>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

inline std::string readFile(const std::string& path) {
    std::ifstream file(path);
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

inline GLuint compileShader(const std::string& source, GLenum type) {
    GLuint shader = glCreateShader(type);
    const char* src = source.c_str();

    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (success == GL_FALSE) {
        const auto buf_size = 512;
        std::array<char, buf_size> infoLog;

        glGetShaderInfoLog(shader, buf_size, nullptr, infoLog.data());
        std::cerr << "Shader compile error: " << infoLog.data() << '\n';
        glDeleteShader(shader);
        return GL_FALSE;
    }

    return shader;
}

inline GLuint loadShaderProgram(const std::string& vertexPath,
                                const std::string& fragmentPath) {
    // Read shader files
    std::string vertexCode = readFile(vertexPath);
    std::string fragmentCode = readFile(fragmentPath);

    // Compile shaders
    GLuint vertexShader = compileShader(vertexCode, GL_VERTEX_SHADER);
    if (vertexShader == GL_FALSE) {
        return GL_FALSE;
    }

    GLuint fragmentShader = compileShader(fragmentCode, GL_FRAGMENT_SHADER);
    if (fragmentShader == GL_FALSE) {
        glDeleteShader(vertexShader);  // delete the previous shader
        return GL_FALSE;
    }

    // Create program
    GLuint program = glCreateProgram();

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);

    glLinkProgram(program);

    // Check linking errors
    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (success == GL_FALSE) {
        const auto buf_size = 512;
        std::array<char, buf_size> infoLog;
        glGetProgramInfoLog(program, buf_size, nullptr, infoLog.data());
        std::cerr << "Program linking error: " << infoLog.data() << '\n';
    }

    // Cleanup
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return program;
}
