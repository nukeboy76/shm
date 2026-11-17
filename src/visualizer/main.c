#include <stdio.h>
#include <GLES3/gl3.h>
#include <GLFW/glfw3.h>
#include "link_shader.h"
#include "shader_compile.h"
#include "vertex_specification.h"

struct Shader {
    char *path;
    GLuint id;
    GLenum type;
};

int main() {
    if (!glfwInit()) {
        printf("Ошибка: не удалось инициализировать GLFW\n");
        return -1;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    GLFWwindow* window = glfwCreateWindow(800, 600, "My Visualizer", NULL, NULL);
    if (window == NULL) {
        printf("Ошибка: не удалось создать окно или контекст GLES 3.0\n");
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    struct Shader vertex = {"./src/visualizer/vertex_shader.glsl", 0, GL_VERTEX_SHADER};
    struct Shader fragment = {"./src/visualizer/fragment_shader.glsl", 0, GL_FRAGMENT_SHADER};

    compile_shader(&vertex.id, vertex.type, vertex.path);
    compile_shader(&fragment.id, fragment.type, fragment.path);

    GLuint shaderProgram = link_shader(vertex.id, fragment.id);
    GLuint vao = vertex_specification();

    while (!glfwWindowShouldClose(window)) {
        glClearColor(0.1f, 0.2f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
