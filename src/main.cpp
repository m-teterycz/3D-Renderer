#include <glad/gl.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iostream>
#include <array>
#include <fstream>
#include <sstream>
#include <string>

void framebuffer_size_callback(GLFWwindow*, int width, int height){
    glViewport(0, 0, width, height);
}

std::string readFile(std::string file_path){
    std::stringstream stream;
    std::ifstream file(file_path);

    if (!file.is_open()){
        std::cout << "File failed to be open or read." << std::endl;
        return "";
    }

    stream << file.rdbuf();

    return stream.str();
}

bool checkShaderCompiled(GLuint ID){
    GLint success = 0;
    glGetShaderiv(ID, GL_COMPILE_STATUS, &success);

    if (success == GL_FALSE){
        std::cout << "Shader failed to compile." << std::endl;
        return false;
    }
    return true;
}

GLFWwindow* initWindow(){
    if (!glfwInit()){
        std::cout << "Failed to initialise glfw." << std::endl;
        return nullptr;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "My Renderer", nullptr, nullptr);

    if (!window){
        std::cout << "Failed to create window." << std::endl;
        return nullptr;
    }

    glfwMakeContextCurrent(window); 

    if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)){
        std::cout << "Failed to load OpenGl functions. " << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return nullptr;
    }
    glEnable(GL_DEPTH_TEST);

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    glViewport(0, 0, width, height);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    glfwSwapInterval(1);


    return window;
}

GLuint createVBO(std::array<float, 144> &vertices){
    GLuint VBO;
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices.data(),
        GL_STATIC_DRAW
    );
    return VBO;
}

GLuint createVAO(){
    GLuint VAO;
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));

    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    return VAO;
}

GLuint createShaders(){
    GLuint vertexShaderID = glCreateShader(GL_VERTEX_SHADER);
    GLuint fragmentShaderID = glCreateShader(GL_FRAGMENT_SHADER);
    GLuint shaderProgram;

    std::string vertexShaderSource = readFile("shaders/vertex.glsl");
    std::string fragmentShaderSource = readFile("shaders/fragment.glsl");
    const char* vertexShaderPtr = vertexShaderSource.c_str();
    const char* fragmentShaderPtr = fragmentShaderSource.c_str();

    glShaderSource(vertexShaderID, 1, &vertexShaderPtr, nullptr);
    glShaderSource(fragmentShaderID, 1, &fragmentShaderPtr, nullptr);

    glCompileShader(vertexShaderID);
    glCompileShader(fragmentShaderID);

    checkShaderCompiled(vertexShaderID);
    checkShaderCompiled(fragmentShaderID);

    shaderProgram = glCreateProgram();

    glAttachShader(shaderProgram, vertexShaderID);
    glAttachShader(shaderProgram, fragmentShaderID);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShaderID);
    glDeleteShader(fragmentShaderID);

    return shaderProgram;

}

GLuint createEBO(){
    std::array<unsigned int, 36> indices = {
        0, 1, 2,  2, 3, 0,       // Front
        4, 7, 6,  6, 5, 4,       // Back
        8, 9, 10, 10, 11, 8,     // Right
        12, 13, 14, 14, 15, 12,   // Left
        16, 17, 18, 18, 19, 16,   // Top
        20, 21, 22, 22, 23, 20    // Bottom
    };

    GLuint EBO;
    glGenBuffers(1, &EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices.data(), GL_STATIC_DRAW);

    return EBO;
}

int main() {
    GLFWwindow* window = initWindow();

    if (!window){
        return -1;
    }

    std::array<float, 144> vertices = {
        // Front face - Red
        -0.5f, -0.5f,  0.5f, 0.1f, 0.0f, 0.0f,
        0.5f, -0.5f,  0.5f, 0.1f, 0.0f, 0.0f,
        0.5f,  0.5f,  0.5f, 0.5f, 1.0f, 0.0f,
        -0.5f,  0.5f,  0.5f, 0.0f, 0.27f, 1.0f,

        // Back face - Green
        -0.5f, -0.5f, -0.5f, 0.0f, 1.0f, 0.0f,
        0.5f, -0.5f, -0.5f, 0.0f, 1.0f, 0.0f,
        0.5f,  0.5f, -0.5f, 0.0f, 1.0f, 0.0f,
        -0.5f,  0.5f, -0.5f, 0.0f, 1.0f, 0.0f,

        // Right face - Blue
        0.5f, -0.5f,  0.5f, 0.0f, 0.0f, 1.0f,
        0.5f, -0.5f, -0.5f, 0.0f, 0.0f, 1.0f,
        0.5f,  0.5f, -0.5f, 0.0f, 0.0f, 1.0f,
        0.5f,  0.5f,  0.5f, 0.0f, 0.0f, 1.0f,

        // Left face - Yellow
        -0.5f, -0.5f, -0.5f, 1.0f, 1.0f, 0.0f,
        -0.5f, -0.5f,  0.5f, 1.0f, 1.0f, 0.0f,
        -0.5f,  0.5f,  0.5f, 1.0f, 1.0f, 0.0f,
        -0.5f,  0.5f, -0.5f, 1.0f, 1.0f, 0.0f,

        // Top face - Magenta
        -0.5f,  0.5f,  0.5f, 1.0f, 0.0f, 1.0f,
        0.5f,  0.5f,  0.5f, 1.0f, 0.0f, 1.0f,
        0.5f,  0.5f, -0.5f, 1.0f, 0.0f, 1.0f,
        -0.5f,  0.5f, -0.5f, 1.0f, 0.0f, 1.0f,

        // Bottom face - Cyan
        -0.5f, -0.5f, -0.5f, 0.0f, 1.0f, 1.0f,
        0.5f, -0.5f, -0.5f, 0.0f, 1.0f, 1.0f,
        0.5f, -0.5f,  0.5f, 0.0f, 1.0f, 1.0f,
        -0.5f, -0.5f,  0.5f, 0.0f, 1.0f, 1.0f
    };

    GLuint VBOid = createVBO(vertices);
    GLuint VAOid = createVAO();
    GLuint EBOid = createEBO();
    GLuint shaderProgram = createShaders();
    glUseProgram(shaderProgram);

    GLuint projectionLocation = glGetUniformLocation(shaderProgram, "projection");
    GLuint viewLocation = glGetUniformLocation(shaderProgram, "view");
    GLuint modelLocation = glGetUniformLocation(shaderProgram, "model");

    glm::mat4 translated_transform(1.0f);
    glm::mat4 identity_matrix(1.0f);
    
    glm::mat4 view = glm::lookAt(
        glm::vec3(0, 0, 3), // camera pos
        glm::vec3(0, 0, 0), // Where to look at
        glm::vec3(0, 1, 0) // which dir is up
    );
    glm::mat4 projection = glm::perspective(glm::radians(45.0f), 1280.0f / 720.0f, 0.1f, 100.0f); // FOV, aspect ratio, 
    glUniformMatrix4fv(projectionLocation, 1, GL_FALSE, glm::value_ptr(projection));
    glUniformMatrix4fv(viewLocation, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(translated_transform));

    float lastFrame = glfwGetTime();
    float angle = 0;
    float angle1 = 0;

    while (!glfwWindowShouldClose(window)){
        float currentFrame = glfwGetTime();
        float dt = currentFrame - lastFrame;
        lastFrame = currentFrame;

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (glfwGetKey(window, GLFW_KEY_LEFT)){
            angle += (10 + glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) * 20) * dt;
        }
        if (glfwGetKey(window, GLFW_KEY_RIGHT)){
            angle -= (10 + glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) * 20) * dt;
        }

        if (glfwGetKey(window, GLFW_KEY_UP)){
            angle1 += (10 + glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) * 20) * dt;
        }
        if (glfwGetKey(window, GLFW_KEY_DOWN)){
            angle1 -= (10 + glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) * 20) * dt;
        }

        translated_transform = glm::rotate(
            identity_matrix,
            glm::radians(angle1),
            glm::vec3(1, 0, 0)
        );

        translated_transform = glm::rotate(
            translated_transform,
            glm::radians(angle),
            glm::vec3(0, 1, 0)
        );

        translated_transform = glm::rotate(
            translated_transform,
            glm::radians(0.0f),
            glm::vec3(0, 0, 1)
        );

        glBindVertexArray(VAOid);
        glUseProgram(shaderProgram);
        glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(translated_transform));
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}