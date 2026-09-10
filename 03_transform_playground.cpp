// =====================================================================
//  ICG202  --  2D Transformation Playground (modern OpenGL + GLM).
//
//  Interactive translate / rotate / scale so you can *feel* how matrices
//  move geometry. A single model matrix is rebuilt each frame from the
//  current translation, rotation and scale, then sent to the vertex
//  shader. Great for the workbook: change one control, watch the effect.
//
//  Requires: GLFW, GLEW, GLM, OpenGL 3.3+.  Build with the provided CMake.
//  Controls:
//    Arrow keys : translate      Q / E : rotate
//    W / S      : scale up/down   Space : reset
//    Esc        : quit
// =====================================================================
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

static const char* VERTEX_SRC = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec3 aColor;
out vec3 vColor;
uniform mat4 uModel;
void main() {
    vColor = aColor;
    gl_Position = uModel * vec4(aPos, 0.0, 1.0);
}
)";

static const char* FRAGMENT_SRC = R"(
#version 330 core
in vec3 vColor;
out vec4 FragColor;
void main() { FragColor = vec4(vColor, 1.0); }
)";

GLuint compile_shader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[512]; glGetShaderInfoLog(s, 512, nullptr, log);
               std::cerr << "Shader error:\n" << log << "\n"; }
    return s;
}
GLuint link_program(const char* vs, const char* fs) {
    GLuint v = compile_shader(GL_VERTEX_SHADER, vs);
    GLuint f = compile_shader(GL_FRAGMENT_SHADER, fs);
    GLuint p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p);
    glDeleteShader(v); glDeleteShader(f);
    return p;
}

// Current transform state, edited live by the keyboard.
struct Transform {
    glm::vec2 translation{0.0f, 0.0f};
    float rotation = 0.0f;    // radians
    float scale = 1.0f;
    void reset() { translation = {0, 0}; rotation = 0; scale = 1; }
};

int main() {
    if (!glfwInit()) { std::cerr << "GLFW init failed\n"; return 1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 800, "ICG202 - Transform Playground", nullptr, nullptr);
    if (!window) { std::cerr << "Window creation failed\n"; glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) { std::cerr << "GLEW init failed\n"; return 1; }

    // A triangle with per-vertex colour.
    float vertices[] = {
        // pos          color
         0.0f,  0.3f,   1.0f, 0.3f, 0.3f,
        -0.3f, -0.3f,   0.3f, 1.0f, 0.4f,
         0.3f, -0.3f,   0.3f, 0.5f, 1.0f,
    };
    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    GLuint program = link_program(VERTEX_SRC, FRAGMENT_SRC);
    GLint model_loc = glGetUniformLocation(program, "uModel");

    Transform t;
    float last = (float)glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        float now = (float)glfwGetTime();
        float dt = now - last; last = now;

        // ---- read input and update the transform state ----
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);
        if (glfwGetKey(window, GLFW_KEY_LEFT)  == GLFW_PRESS) t.translation.x -= dt;
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) t.translation.x += dt;
        if (glfwGetKey(window, GLFW_KEY_UP)    == GLFW_PRESS) t.translation.y += dt;
        if (glfwGetKey(window, GLFW_KEY_DOWN)  == GLFW_PRESS) t.translation.y -= dt;
        if (glfwGetKey(window, GLFW_KEY_Q)     == GLFW_PRESS) t.rotation += dt;
        if (glfwGetKey(window, GLFW_KEY_E)     == GLFW_PRESS) t.rotation -= dt;
        if (glfwGetKey(window, GLFW_KEY_W)     == GLFW_PRESS) t.scale += dt;
        if (glfwGetKey(window, GLFW_KEY_S)     == GLFW_PRESS) t.scale = glm::max(0.1f, t.scale - dt);
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) t.reset();

        // ---- compose the model matrix: T * R * S ----
        glm::mat4 model(1.0f);
        model = glm::translate(model, glm::vec3(t.translation, 0.0f));
        model = glm::rotate(model, t.rotation, glm::vec3(0, 0, 1));
        model = glm::scale(model, glm::vec3(t.scale, t.scale, 1.0f));

        glClearColor(0.10f, 0.11f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(program);
        glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(model));
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glfwTerminate();
    return 0;
}
