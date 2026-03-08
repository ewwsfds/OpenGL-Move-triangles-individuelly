#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <glm/glm.hpp>
#include <vector>

// Struct to hold both offset and color
struct InstanceData {
    glm::vec3 offset;
    glm::vec3 color;
};

// Vertex shader: supports instancing via a per-instance struct
const char* vertexShaderSource = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 instanceOffset;
layout(location = 2) in vec3 instanceColor;

out vec3 ourColor;

void main()
{
    gl_Position = vec4(aPos + instanceOffset, 1.0);
    ourColor = instanceColor;
}
)";

// Fragment shader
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

    GLFWwindow* window = glfwCreateWindow(1000, 900, "Instanced Triangles Single Vector", NULL, NULL);
    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD\n";
        return -1;
    }

    glViewport(0, 0, 1000, 900);

    // Triangle vertices (we reuse for all instances)
    float vertices[] = {
        -0.45f, -0.5f, 0.0f,
         0.45f, -0.5f, 0.0f,
         0.0f,  0.5f, 0.0f
    };

    // All instances: position + color in one vector
    std::vector<InstanceData> instances = {
        {{-0.45f, 0.0f, 0.0f}, {1.0f, 0.5f, 0.2f}}, // first triangle (orange)
        {{0.45f, 0.0f, 0.0f}, {0.0f, 1.0f, 1.0f}}   // second triangle (cyan)
    };

    unsigned int VAO, VBO, instanceVBO[2];
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(2, instanceVBO);

    glBindVertexArray(VAO);

    // Vertex buffer
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Instance offset buffer
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO[0]);
    glBufferData(GL_ARRAY_BUFFER, instances.size() * sizeof(InstanceData), instances.data(), GL_DYNAMIC_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(InstanceData), (void*)0); // offset at start
    glEnableVertexAttribArray(1);
    glVertexAttribDivisor(1, 1);

    // Instance color buffer
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO[1]);
    glBufferData(GL_ARRAY_BUFFER, instances.size() * sizeof(InstanceData), instances.data(), GL_DYNAMIC_DRAW);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(InstanceData), (void*)(offsetof(InstanceData, color)));
    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1);

    // Compile shaders
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    float offsetX = 0.0f;

    while (!glfwWindowShouldClose(window))
    {
        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Move first triangle right
        offsetX += 0.001f;
        instances[0].offset.x = offsetX;

        // Spawn a new red triangle moving left when R is pressed
        if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
        {
            instances.push_back({ {0.8f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f} });
        }

        // Move last red triangle left
        if (instances.size() > 2) instances.back().offset.x -= 0.002f;

        // Update GPU buffers
        glBindBuffer(GL_ARRAY_BUFFER, instanceVBO[0]);
        glBufferData(GL_ARRAY_BUFFER, instances.size() * sizeof(InstanceData), instances.data(), GL_DYNAMIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, instanceVBO[1]);
        glBufferData(GL_ARRAY_BUFFER, instances.size() * sizeof(InstanceData), instances.data(), GL_DYNAMIC_DRAW);
          
        glUseProgram(shaderProgram);
        glBindVertexArray(VAO);
        glDrawArraysInstanced(GL_TRIANGLES, 0, 3, instances.size());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
}
