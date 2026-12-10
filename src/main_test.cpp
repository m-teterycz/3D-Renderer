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

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    glViewport(0, 0, width, height);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    glfwSwapInterval(1);


    return window;
}

GLuint createVBO(){
    std::array<float, 18> vertices = {
        -0.5f, -0.5f, 0.0f,
        0.5f, -0.5f, 0.0f,
        0.0f,  0.5f, 0.0f,
        -0.8f,  0.2f, 0.0f,
        -0.2f,  0.2f, 0.0f,
        -0.5f,  0.8f, 0.0f
    };

    GLuint VBO;
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        &vertices,
        GL_STATIC_DRAW
    );
    return VBO;
}

GLuint createVAO(){
    GLuint VAO;
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 12, (void*)0);

    glEnableVertexAttribArray(0);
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

int main() {
    GLFWwindow* window = initWindow();

    if (!window){
        return -1;
    }

    GLuint VBOid = createVBO();
    GLuint VAOid = createVAO();
    GLuint shaderProgram = createShaders();
    glUseProgram(shaderProgram);

    GLuint colorLocation = glGetUniformLocation(shaderProgram, "triangle_col");
    GLuint transformLocation = glGetUniformLocation(shaderProgram, "transform");

    glm::mat4 identity_transform(1.0f);
    glm::mat4 translated_transform(1.0f);
    translated_transform = glm::rotate(translated_transform, glm::radians(45.0f), glm::vec3(0, 0, 1));

    float start_time = glfwGetTime();
    while (!glfwWindowShouldClose(window)){
        float time = glfwGetTime();
        translated_transform = glm::rotate(identity_transform, glm::radians(time - start_time), glm::vec3(0, 0, 1));

        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);
        glBindVertexArray(VAOid);

        glUniform4f(colorLocation, 0.0f, 1.0f, 1.0f, 1.0f);
        glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(translated_transform));
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glUniform4f(colorLocation, 1.0f, 1.0f, 1.0f, 1.0f);
        glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(identity_transform));
        glDrawArrays(GL_TRIANGLES, 3, 3);


        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}