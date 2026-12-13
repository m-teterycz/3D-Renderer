#include <glad/gl.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>

struct MouseState {
    double lastX = 0.0;
    double lastY = 0.0;

    float xOffset = 0.0f;
    float yOffset = 0.0f;

    bool firstMouse = true;
};

void framebuffer_size_callback(GLFWwindow*, int width, int height){
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos){
    MouseState* mouse = static_cast<MouseState*>(glfwGetWindowUserPointer(window));

    if (mouse->firstMouse){
        mouse->firstMouse = false;
        mouse->lastX = xpos;
        mouse->lastY = ypos;
        return;
    }
    mouse->xOffset += static_cast<float>(xpos - mouse->lastX);
    mouse->yOffset += static_cast<float>(mouse->lastY - ypos);
    mouse->lastX = xpos;
    mouse->lastY = ypos;
}

void updateCameraDirection(float yaw, float pitch, glm::vec3 &cameraFront){
    cameraFront.x = std::cos(glm::radians(yaw))
                * std::cos(glm::radians(pitch));

    cameraFront.y = std::sin(glm::radians(pitch));

    cameraFront.z = std::sin(glm::radians(yaw))
                * std::cos(glm::radians(pitch));

    cameraFront = glm::normalize(cameraFront);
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

void drawCubes(std::vector<glm::vec3> &centres, GLint &modelLocation, int indices_size){
    for (const glm::vec3 centre : centres){
        glm::mat4 Model(1.0f);
        Model = glm::translate(Model, centre);
        glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(Model));
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_size), GL_UNSIGNED_INT, nullptr);
    }
}

void handleInputs(GLFWwindow *window, float dt, glm::vec3 &cameraFront, glm::vec3 &cameraUp, glm::vec3 &cameraPos){
    glm::vec3 cameraRight = glm::normalize(glm::cross(cameraFront, cameraUp));
    float camera_speed = 2.5f * dt;
    glm::vec3 movement(0.0f, 0.0f, 0.0f);
    if (glfwGetKey(window, GLFW_KEY_ESCAPE)){
        glfwDestroyWindow(window);
        glfwTerminate();
    }
    if (glfwGetKey(window, GLFW_KEY_W)){
        movement += cameraFront;
    }
    if (glfwGetKey(window, GLFW_KEY_S)){
        movement -= cameraFront;
    }
    if (glfwGetKey(window, GLFW_KEY_D)){
        movement += cameraRight;
    }
    if (glfwGetKey(window, GLFW_KEY_A)){
        movement -= cameraRight;
    }
    if (glfwGetKey(window, GLFW_KEY_SPACE)){
        movement += cameraUp;
    }
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL)){
        movement -= cameraUp;
    }
    if (glm::length(movement) > 0.0f){
        cameraPos += glm::normalize(movement) * camera_speed;
    }
}

GLFWwindow* initWindow(int &width, int &height){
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

    glfwGetFramebufferSize(window, &width, &height);
    glViewport(0, 0, width, height);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    glfwSwapInterval(1);


    return window;
}

GLuint createVBO(const std::vector<float> &vertices){
    GLuint VBO;
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(float),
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

GLuint createEBO(std::vector<unsigned int> &indices){
    GLuint EBO;
    glGenBuffers(1, &EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    return EBO;
}

int main() {
    int width = 1280;
    int height = 720;
    GLFWwindow* window = initWindow(width, height);

    if (!window){
        return -1;
    }

    MouseState mouse;
    glfwSetWindowUserPointer(window, &mouse);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    std::vector<float> vertices = {
        -0.5f, -0.5f, -0.5f,    1.0f, 0.0f, 0.0f,
        0.5f, -0.5f, -0.5f,    0.0f, 1.0f, 0.0f,
        0.5f,  0.5f, -0.5f,    0.0f, 0.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,    1.0f, 1.0f, 0.0f,

        -0.5f, -0.5f,  0.5f,    1.0f, 0.0f, 1.0f,
        0.5f, -0.5f,  0.5f,    0.0f, 1.0f, 1.0f,
        0.5f,  0.5f,  0.5f,    1.0f, 1.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,    1.0f, 0.5f, 0.0f
    };
    std::vector<unsigned int> indices = { // For one cube
        4, 5, 6,
        4, 6, 7,
        1, 0, 3,
        1, 3, 2,
        5, 1, 2,
        5, 2, 6,
        0, 4, 7,
        0, 7, 3,
        7, 6, 2,
        7, 2, 3,
        0, 1, 5,
        0, 5, 4
    };

    std::vector<glm::vec3> cubeCentres = {
        {-3.75f,  1.5f, -4.0f},
        {-1.25f, -1.5f, -4.0f},
        { 1.25f,  1.5f, -4.0f},
        { 3.75f, -1.5f, -4.0f},
        {-3.75f, -1.5f, -7.0f},
        {-1.25f,  1.5f, -7.0f},
        { 1.25f, -1.5f, -7.0f},
        { 3.75f,  1.5f, -7.0f},
        {-3.75f,  1.5f, -10.0f},
        {-1.25f, -1.5f, -10.0f},
        { 1.25f,  1.5f, -10.0f},
        { 3.75f, -1.5f, -10.0f},
        {-3.75f, -1.5f, -13.0f},
        {-1.25f,  1.5f, -13.0f},
        { 1.25f, -1.5f, -13.0f},
        { 3.75f,  1.5f, -13.0f},
        {-3.75f,  1.5f, -16.0f},
        {-1.25f, -1.5f, -16.0f},
        { 1.25f,  1.5f, -16.0f},
        { 3.75f, -1.5f, -16.0f}
    };

    GLuint VBOid = createVBO(vertices);
    GLuint VAOid = createVAO();
    GLuint EBOid = createEBO(indices);
    GLuint shaderProgram = createShaders();
    glUseProgram(shaderProgram);

    GLint projectionLocation = glGetUniformLocation(shaderProgram, "projection");
    GLint viewLocation = glGetUniformLocation(shaderProgram, "view");
    GLint modelLocation = glGetUniformLocation(shaderProgram, "model");

    glm::vec3 cameraPos(0, 0, 3);
    glm::vec3 cameraFront(0, 0, -1);
    glm::vec3 cameraUp(0, 1, 0);

    float lastFrame = glfwGetTime();
    float yaw = -90.0f;
    float pitch = 0.0f;
    float sensitivity = 0.2f;

    glBindVertexArray(VAOid);
    glUseProgram(shaderProgram);
    while (!glfwWindowShouldClose(window)){
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float currentFrame = glfwGetTime();
        float dt = currentFrame - lastFrame;
        lastFrame = currentFrame;

        handleInputs(window, dt, cameraFront, cameraUp, cameraPos);

        yaw += mouse.xOffset * sensitivity;
        pitch += mouse.yOffset * sensitivity;

        mouse.xOffset = 0.0f;
        mouse.yOffset = 0.0f;

        pitch = glm::clamp(pitch, -89.0f, 89.0f);

        updateCameraDirection(yaw, pitch, cameraFront);

        glfwGetFramebufferSize(window, &width, &height);
    
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), static_cast<float>(width) / static_cast<float>(height), 0.1f, 100.0f); // FOV, aspect ratio, 
        glUniformMatrix4fv(projectionLocation, 1, GL_FALSE, glm::value_ptr(projection));

        glm::mat4 view = glm::lookAt(
            cameraPos,
            cameraPos + cameraFront,
            cameraUp
        );

        glUniformMatrix4fv(viewLocation, 1, GL_FALSE, glm::value_ptr(view));

        drawCubes(cubeCentres, modelLocation, indices.size());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}