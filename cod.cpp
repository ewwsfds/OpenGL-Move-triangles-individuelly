#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <glm/glm.hpp>
#include <vector>

// Vertex shader: now supports instancing via a per-instance offset
const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in vec3 instanceOffset; // new: per-instance position

out vec3 ourColor;

void main()
{
    gl_Position = vec4(aPos + instanceOffset, 1.0); // add per-instance offset
    ourColor = aColor;
}
)";

// Fragment shader (same)
const char* fragmentShaderSource = R"(
#version 330 core
in vec3 ourColor;
out vec4 FragColor;

void main()
{
    FragColor = vec4(ourColor, 1.0);
}
)";

int WinMain()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1000, 900, "Instanced Triangles", NULL, NULL);
    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD\n";
        return -1;
    }

    glViewport(0, 0, 1000, 900);

    // Vertex data: 2 triangles (each with position + color)
    float vertices[] = {
        // first triangle
        -0.9f, -0.5f, 0.0f,  1.0f, 0.5f, 0.2f,
         0.0f, -0.5f, 0.0f,  1.0f, 0.5f, 0.2f,
        -0.45f, 0.5f, 0.0f,  1.0f, 0.5f, 0.2f,

        // second triangle
         0.0f, -0.5f, 0.0f,  0.0f, 1.0f, 1.0f,
         0.9f, -0.5f, 0.0f,  0.0f, 1.0f, 1.0f,
         0.45f, 0.5f, 0.0f,  0.0f, 1.0f, 1.0f
    };

    // Offsets for each instance (triangle) - you can control these individually
    std::vector<glm::vec3> offsets = {
        glm::vec3(0.0f, 0.0f, 0.0f), // first triangle
        glm::vec3(0.0f, 0.0f, 0.0f)  // second triangle
    };

    unsigned int VAO, VBO, instanceVBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &instanceVBO);

    glBindVertexArray(VAO);

    // Vertex data
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Instance offset attribute
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
    glBufferData(GL_ARRAY_BUFFER, offsets.size() * sizeof(glm::vec3), offsets.data(), GL_DYNAMIC_DRAW);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1); // IMPORTANT: tells OpenGL this is per-instance

    // Compile shaders
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    // Shader program
    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    float offsetX = 0.0f;

    // Render loop
    while (!glfwWindowShouldClose(window))
    {
        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // update first triangle offset individually
        offsetX += 0.001f;
        offsets[0].x = offsetX;

        // send updated offsets to GPU
        glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, offsets.size() * sizeof(glm::vec3), offsets.data());

        glUseProgram(shaderProgram);
        glBindVertexArray(VAO);

        // Instanced draw: draws both triangles in **one call**
        glDrawArraysInstanced(GL_TRIANGLES, 0, 3, offsets.size()); // 3 vertices per triangle, N instances

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
}
