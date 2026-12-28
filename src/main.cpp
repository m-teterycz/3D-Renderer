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
#include <charconv>
#include <array>
#include <filesystem>
#include <algorithm>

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

std::vector<Vertex> readBinaryStl(std::string PATH){
    std::vector<Vertex> data;
    std::uint32_t count = 0;
    std::ifstream file(PATH, std::ios::binary);

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);

    if (!file){
        std::cout << "Failed to read file." << std::endl;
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

std::array<glm::vec3, 2> getBoundingBox(const std::vector<Vertex>& vertices){
    if (vertices.size() == 0){
        return std::array<glm::vec3, 2>{glm::vec3{}, glm::vec3{}};
    }

    glm::vec3 min = vertices[0].position;
    glm::vec3 max = vertices[0].position;
    for (const Vertex& vertex : vertices){
        for (int i = 0; i < 3; i++){
            if (vertex.position[i] < min[i]){
                min[i] = vertex.position[i];
            }
            else if (vertex.position[i] > max[i]){
                max[i] = vertex.position[i];
            }
        }
    }
    return {min, max};
}

glm::mat4 getModelMatrix(const std::array<glm::vec3, 2>& boundingBoxCoords, float size_to_fit, glm::mat4 &rotation){
    glm::vec3 centre = glm::vec3{(boundingBoxCoords[0] + boundingBoxCoords[1]) / 2.0f};

    float longest_side = std::max(boundingBoxCoords[1].x - boundingBoxCoords[0].x, boundingBoxCoords[1].y - boundingBoxCoords[0].y);
    longest_side = std::max(longest_side, boundingBoxCoords[1].z - boundingBoxCoords[0].z);

    if (longest_side <= 0){
        std::cout << "Cannot divide by 0. getModelMatrix" << std::endl;
        return glm::mat4(1.0f);
    };

    float scale = size_to_fit / longest_side;
    return rotation * glm::scale(glm::mat4(1.0f), glm::vec3(scale)) * glm::translate(glm::mat4(1.0f), -centre) * glm::mat4(1.0f);
}

int main(int argc, char* argv[]) {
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

    std::string PATH = (ASSET_DIR "Stanford_Bunny.stl");
    if (argc == 2){
        PATH = argv[1];
    }

    std::vector<Vertex> loadedVertices = readStl(PATH);
    if (loadedVertices.size() == 0){
        std::cout << "Failed to load vertices from: " << PATH << std::endl;
    }
    else{
        std::vector<unsigned int> indicesForLoaded;
        for (unsigned int i = 0; i < loadedVertices.size(); i++){
            indicesForLoaded.push_back(i);
        }

    {
        Mesh loadedMesh(loadedVertices, indicesForLoaded);
    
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

    glm::mat4 stlRotation(1.0f);

    stlRotation = glm::rotate(stlRotation, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));

    glm::mat4 modelMatrixBinary = getModelMatrix(getBoundingBox(loadedVertices), 2.0f, stlRotation);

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

        glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(modelMatrixBinary));
        loadedMesh.draw();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    }
    }
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}