#include <glad/gl.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "mesh.hpp"
#include "Vertex.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <random>
#include <algorithm>
#include <charconv>
#include <array>
#include <filesystem>

struct MouseState {
    double lastX = 0.0;
    double lastY = 0.0;

    float xOffset = 0.0f;
    float yOffset = 0.0f;

    bool firstMouse = true;
};

struct centreAndRotationSpeed {
    glm::vec3 centre = {0.0f, 0.0f, 0.0f};
    float rotation = 0;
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

std::vector<Vertex> readBinaryStl(std::string PATH){
    std::vector<Vertex> data;
    std::uint32_t count = 0;
    std::ifstream file(PATH, std::ios::binary);

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);

    if (!file){
        std::cout << "Failed to read file.";
    }
    else{
        char skip[80];
        file.read(skip, 80); // skip the header.

        file.read(reinterpret_cast<char*>(&count), sizeof(count));
        data.reserve(count * 3);

        for (int i = 0; i < count; i++){
            glm::vec3 v1;
            glm::vec3 v2;
            glm::vec3 v3;

            file.read(skip, 12); // skip the normal;
            file.read(reinterpret_cast<char*>(&v1), sizeof(v1));
            file.read(reinterpret_cast<char*>(&v2), sizeof(v2));
            file.read(reinterpret_cast<char*>(&v3), sizeof(v3));
            file.read(skip, 2);
            
            glm::vec3 normal = glm::normalize(glm::cross(v2 - v1, v3 - v1));
            glm::vec3 colour(dist(gen), dist(gen), dist(gen));
            data.push_back({v1, colour, normal});
            data.push_back({v2, colour, normal});
            data.push_back({v3, colour, normal});
        }
    }
    return data;
}

std::vector<Vertex> readASCIIStl(std::string PATH){
    std::vector<Vertex> data;
    std::vector<glm::vec3> vertex_group;
    std::ifstream file(PATH);

    std::string line;
    bool parse_ok = true;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);

    if (!file.is_open()) {
        std::cout << "Error: Could not open the file.\n";
        return data;
    }

    while (std::getline(file, line)){
        size_t start_index = line.find("vertex");
        if (start_index != std::string::npos){
            const char* start_p = line.data() + start_index + 6;
            const char* end_p = line.data() + line.size();
            std::array<float, 3> coords;
            
            for (int i = 0; i < 3; i++){
                while (start_p < end_p && (*start_p == ' ' || *start_p == '\t')){
                    start_p++;
                }
                auto result = std::from_chars(start_p, end_p, coords[i]);

                if (result.ec != std::errc{}){
                    parse_ok = false;
                    break;
                }

                start_p = result.ptr;
            }

            vertex_group.push_back({coords[0], coords[1], coords[2]});
            
            if (vertex_group.size() == 3){
                if (parse_ok){
                    glm::vec3 normal = glm::normalize(glm::cross(vertex_group[1] - vertex_group[0], vertex_group[2] - vertex_group[0]));
                    glm::vec3 colour(dist(gen), dist(gen), dist(gen));

                    data.push_back({vertex_group[0], colour, normal});
                    data.push_back({vertex_group[1], colour, normal});
                    data.push_back({vertex_group[2], colour, normal});
                }
                vertex_group.clear();
                parse_ok = true;
            }
        }
    }
    return data;
}

std::vector<Vertex> readStl(std::string PATH){
    std::ifstream file(PATH, std::ios::binary);
    std::uint32_t triangle_count = 0;

    if (!file){
        std::cout << "Failed to read the STL file. ";
        return std::vector<Vertex>{};
    }

    char skip[80];
    file.read(skip, 80);
    file.read(reinterpret_cast<char*>(&triangle_count), sizeof(triangle_count));
    std::uintmax_t expected_size = std::uintmax_t(triangle_count) * 50 + 84;
    std::uintmax_t actual_size = std::filesystem::file_size(PATH);
    
    if (expected_size == actual_size){
        return readBinaryStl(PATH);
    }
    return readASCIIStl(PATH);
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
        GLint logLength = 0;
        glGetShaderiv(ID, GL_INFO_LOG_LENGTH, &logLength);

        std::vector<GLchar> infoLog(logLength);
        glGetShaderInfoLog(ID, logLength, nullptr, infoLog.data());

        std::cout << "Shader failed to compile." << std::endl;
        std::cout << infoLog.data() << std::endl;
        return false;
    }
    return true;
}

void checkProgramLinked(GLuint ID){
    GLint logLength = 0;
    GLint success = 0;

    glGetProgramiv(ID, GL_LINK_STATUS, &success);
    if (success == GL_FALSE){
        glGetProgramiv(ID, GL_INFO_LOG_LENGTH, &logLength);
        std::vector<GLchar> infoLog(logLength);

        glGetProgramInfoLog(ID, logLength, nullptr, infoLog.data());

        std::cout << "Shader program failed to link. " << infoLog.data();
    }
}

void handleInputs(GLFWwindow *window, float dt, glm::vec3 &cameraFront, glm::vec3 &cameraUp, glm::vec3 &cameraPos){
    glm::vec3 cameraRight = glm::normalize(glm::cross(cameraFront, cameraUp));
    glm::vec3 movement(0.0f, 0.0f, 0.0f);
    int multiplier = 1;

    if (glfwGetKey(window, GLFW_KEY_ESCAPE)){
        glfwSetWindowShouldClose(window, GLFW_TRUE);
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
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT)){
        multiplier = 10;
    }

    float camera_speed = 2.5f * dt * multiplier;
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

GLuint createShaders(){
    GLuint vertexShaderID = glCreateShader(GL_VERTEX_SHADER);
    GLuint fragmentShaderID = glCreateShader(GL_FRAGMENT_SHADER);
    GLuint shaderProgram;

    std::string vertexShaderSource = readFile(ASSET_DIR "shaders/vertex.glsl");
    std::string fragmentShaderSource = readFile(ASSET_DIR "shaders/fragment.glsl");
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

    checkProgramLinked(shaderProgram);

    glDeleteShader(vertexShaderID);
    glDeleteShader(fragmentShaderID);

    return shaderProgram;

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

    std::vector<Vertex> loadedVertices = readStl(ASSET_DIR "Stanford_Bunny.stl");
    std::vector<Vertex> loadedASCIIVertices = readStl(ASSET_DIR "ascii-cube.stl");

    std::vector<Vertex> vertices = {
        // FRONT (+Z) - Red
        {{-0.5f, -0.5f,  0.5f}, {1, 0, 0}, { 0,  0,  1}},
        {{ 0.5f, -0.5f,  0.5f}, {1, 0, 0}, { 0,  0,  1}},
        {{ 0.5f,  0.5f,  0.5f}, {1, 0, 0}, { 0,  0,  1}},
        {{-0.5f,  0.5f,  0.5f}, {1, 0, 0}, { 0,  0,  1}},

        // BACK (-Z) - Green
        {{ 0.5f, -0.5f, -0.5f}, {0, 1, 0}, { 0,  0, -1}},
        {{-0.5f, -0.5f, -0.5f}, {0, 1, 0}, { 0,  0, -1}},
        {{-0.5f,  0.5f, -0.5f}, {0, 1, 0}, { 0,  0, -1}},
        {{ 0.5f,  0.5f, -0.5f}, {0, 1, 0}, { 0,  0, -1}},

        // RIGHT (+X) - Blue
        {{ 0.5f, -0.5f,  0.5f}, {0, 0, 1}, { 1,  0,  0}},
        {{ 0.5f, -0.5f, -0.5f}, {0, 0, 1}, { 1,  0,  0}},
        {{ 0.5f,  0.5f, -0.5f}, {0, 0, 1}, { 1,  0,  0}},
        {{ 0.5f,  0.5f,  0.5f}, {0, 0, 1}, { 1,  0,  0}},

        // LEFT (-X) - Yellow
        {{-0.5f, -0.5f, -0.5f}, {1, 1, 0}, {-1,  0,  0}},
        {{-0.5f, -0.5f,  0.5f}, {1, 1, 0}, {-1,  0,  0}},
        {{-0.5f,  0.5f,  0.5f}, {1, 1, 0}, {-1,  0,  0}},
        {{-0.5f,  0.5f, -0.5f}, {1, 1, 0}, {-1,  0,  0}},

        // TOP (+Y) - Magenta
        {{-0.5f,  0.5f,  0.5f}, {1, 0, 1}, { 0,  1,  0}},
        {{ 0.5f,  0.5f,  0.5f}, {1, 0, 1}, { 0,  1,  0}},
        {{ 0.5f,  0.5f, -0.5f}, {1, 0, 1}, { 0,  1,  0}},
        {{-0.5f,  0.5f, -0.5f}, {1, 0, 1}, { 0,  1,  0}},

        // BOTTOM (-Y) - Cyan
        {{-0.5f, -0.5f, -0.5f}, {0, 1, 1}, { 0, -1,  0}},
        {{ 0.5f, -0.5f, -0.5f}, {0, 1, 1}, { 0, -1,  0}},
        {{ 0.5f, -0.5f,  0.5f}, {0, 1, 1}, { 0, -1,  0}},
        {{-0.5f, -0.5f,  0.5f}, {0, 1, 1}, { 0, -1,  0}}
    };

    std::vector<unsigned int> indices = {
        0,  1,  2,    2,  3,  0,  // Front
        4,  5,  6,    6,  7,  4,  // Back
        8,  9, 10,   10, 11,  8,  // Right
        12, 13, 14,   14, 15, 12,  // Left
        16, 17, 18,   18, 19, 16,  // Top
        20, 21, 22,   22, 23, 20   // Bottom
    };
    
    std::vector<unsigned int> indicesForLoaded;
    for (unsigned int i = 0; i < loadedVertices.size(); i++){
        indicesForLoaded.push_back(i);
    }

    std::vector<unsigned int> indicesForASCIILoaded;
    for (unsigned int i = 0; i < loadedASCIIVertices.size(); i++){
        indicesForASCIILoaded.push_back(i);
    }

    std::vector<centreAndRotationSpeed> cubeCentres = {
        {{-3.75f,  1.5f,  -4.0f},  1.0f},
        {{-1.25f, -1.5f,  -4.0f}, -0.6f},
        {{ 1.25f,  1.5f,  -4.0f},  1.8f},
        {{ 3.75f, -1.5f,  -4.0f}, -1.3f},
        {{-3.75f, -1.5f,  -7.0f},  0.4f},
        {{-1.25f,  1.5f,  -7.0f}, -2.0f},
        {{ 1.25f, -1.5f,  -7.0f},  0.9f},
        {{ 3.75f,  1.5f,  -7.0f}, -0.3f},
        {{-3.75f,  1.5f, -10.0f},  2.4f},
        {{-1.25f, -1.5f, -10.0f}, -1.1f},
        {{ 1.25f,  1.5f, -10.0f},  0.7f},
        {{ 3.75f, -1.5f, -10.0f}, -1.7f},
        {{-3.75f, -1.5f, -13.0f},  1.5f},
        {{-1.25f,  1.5f, -13.0f}, -0.8f},
        {{ 1.25f, -1.5f, -13.0f},  2.1f},
        {{ 3.75f,  1.5f, -13.0f}, -1.4f},
        {{-3.75f,  1.5f, -16.0f},  0.5f},
        {{-1.25f, -1.5f, -16.0f}, -2.2f},
        {{ 1.25f,  1.5f, -16.0f},  1.2f},
        {{ 3.75f, -1.5f, -16.0f}, -0.9f}
    };

    {
        Mesh mesh(vertices, indices);
        Mesh loadedMesh(loadedVertices, indicesForLoaded);
        Mesh ASCIILoadedMesh(loadedASCIIVertices, indicesForASCIILoaded);

    GLuint shaderProgram = createShaders();
    glUseProgram(shaderProgram);

    GLint projectionLocation = glGetUniformLocation(shaderProgram, "projection");
    GLint viewLocation = glGetUniformLocation(shaderProgram, "view");
    GLint modelLocation = glGetUniformLocation(shaderProgram, "model");
    GLint lightDirLocation = glGetUniformLocation(shaderProgram, "lightDir");
    GLint ambientLocation = glGetUniformLocation(shaderProgram, "ambient");
    GLint cameraLocation = glGetUniformLocation(shaderProgram, "cameraPos");

    glm::vec3 cameraPos(0, 0, 3);
    glm::vec3 cameraFront(0, 0, -1);
    glm::vec3 cameraUp(0, 1, 0);
    glm::vec3 lightDir(-0.5f, 1.0f, 1.0f);

    glm::mat4 identity(1.0f);
    glm::mat4 stlRotation(1.0f);
    glm::mat4 rotation(1.0f);

    stlRotation = glm::rotate(stlRotation, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    stlRotation = glm::scale(stlRotation, glm::vec3(0.02f));

    float lastFrame = glfwGetTime();
    float yaw = -90.0f;
    float pitch = 0.0f;
    float sensitivity = 0.2f;
    float ambient = 0.2f;
    int frames = 0;
    double lastReport = glfwGetTime();

    glUseProgram(shaderProgram);
    while (!glfwWindowShouldClose(window)){
        glUniform1f(ambientLocation, ambient);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float currentFrame = glfwGetTime();
        float dt = currentFrame - lastFrame;
        lastFrame = currentFrame;

        frames++;
        double now = glfwGetTime();
        if (now - lastReport >= 1.0){
            std::cout << frames / (now - lastReport) << " FPS" << std::endl;
            std::cout << loadedASCIIVertices.size() << std::endl;
            frames = 0;
            lastReport = now;
        }

        handleInputs(window, dt, cameraFront, cameraUp, cameraPos);

        yaw += mouse.xOffset * sensitivity;
        pitch += mouse.yOffset * sensitivity;

        mouse.xOffset = 0.0f;
        mouse.yOffset = 0.0f;

        pitch = glm::clamp(pitch, -89.0f, 89.0f);

        updateCameraDirection(yaw, pitch, cameraFront);

        glfwGetFramebufferSize(window, &width, &height);
    
        glm::mat4 projection = glm::perspective(glm::radians(65.0f), static_cast<float>(width) / static_cast<float>(height), 0.1f, 100.0f); // FOV, aspect ratio, 
        glUniformMatrix4fv(projectionLocation, 1, GL_FALSE, glm::value_ptr(projection));

        glm::mat4 view = glm::lookAt(
            cameraPos,
            cameraPos + cameraFront,
            cameraUp
        );

        glUniformMatrix4fv(viewLocation, 1, GL_FALSE, glm::value_ptr(view));

        glUniform3fv(lightDirLocation, 1, glm::value_ptr(lightDir));
        glUniform3fv(cameraLocation, 1, glm::value_ptr(cameraPos));
        
        for (const auto& cube : cubeCentres){
            glm::mat4 translated = glm::translate(identity, cube.centre) * glm::rotate(rotation, currentFrame * cube.rotation, glm::vec3(0.0f, 1.0f, 0.0f));
            glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(translated));
            mesh.draw();
        }

        glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(stlRotation));
        loadedMesh.draw();

        glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(stlRotation));
        ASCIILoadedMesh.draw();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    }
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}