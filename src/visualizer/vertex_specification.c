#include "GLES3/gl3.h"

GLuint vertex_specification() {
    GLfloat vertices[] = {
        -0.5f, -0.2886750f, .0f, 0.f, 0.0f, 1.0f,
         0.5f, -0.2886750f, 0.0f, 1.f, 0.0f, 0.0f,
         0.0f,  0.5773500f, 0.0f, 0.f, 1.f, 0.f,
    };

    GLuint vao, vbo;

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    return vao;
}
