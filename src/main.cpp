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

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

std::string read_file(std::string file_path){
    std::stringstream stream;
    std::ifstream file(file_path);

    if (!file.is_open()) {
        std::cout << "Failed to open vertex shader\n";
    }

    stream << file.rdbuf();

    return stream.str();
}

void testShaderCompilation(GLuint shader_ID){
    GLint success;
    glGetShaderiv(shader_ID, GL_COMPILE_STATUS, &success);

    if (success == GL_TRUE){
        std::cout << "Compiled successfully." << std::endl;
    }
    else{
        std::cout << "Failed to Compile " << shader_ID; 
    }
}

int main() {
    // Initialise GLFW
    if (!glfwInit()) {
        std::cout << "Failed to initialise GLFW\n";
        return -1;
    }

    // Request OpenGL 3.3 Core
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3); // Use OpenGL version 3.x
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3); // specify x is 3 so 3.3
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); // Load core profile basically remove all old stuff

    // Create window
    GLFWwindow* window = glfwCreateWindow(
        1280, 720, "My Renderer", nullptr, nullptr
    ); // width, height, title text, windowed mode instead of window full, dont share resources with other windows.

    if (!window) {
        std::cout << "Failed to create window\n";
        glfwTerminate(); // frees system resources 
        return -1;
    } // if window isnt created it just shuts down.

    // Activate OpenGL context
    glfwMakeContextCurrent(window); // 

    // Load OpenGL functions
    if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)) {
        std::cout << "Failed to initialise GLAD\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    // Set viewport
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback); // resize automatically

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    glViewport(0, 0, width, height);

    // Enable VSync
    glfwSwapInterval(1);

    std::cout << "OpenGL version: "
              << glGetString(GL_VERSION) << '\n'; // just shows gl version

    // TRIANGLE SETUP              
    std::array<float, 9> vertices = {
        -0.5f, -0.5f, 0.0f,
        0.5f, -0.5f, 0.0f,
        0.0f,  0.5f, 0.0f
    };

    // VBO actually stores the vertex data itself.
    unsigned int VBO;
    glGenBuffers(1, &VBO); // make 1 buffer and VBO will store the address of this VBO
    glBindBuffer(GL_ARRAY_BUFFER, VBO); // make gl use this specific buffer
    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        &vertices,
        GL_STATIC_DRAW
    );

    // VAO how to actually interpret the data

    unsigned int VAO;
    glGenVertexArrays(1, &VAO); // create the info with VAO var as the reference to it.
    glBindVertexArray(VAO); // specify this is the VAO we r using rn.

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        3 * sizeof(float),
        (void*)0
    ); // specifies attribute location, the number of vals per vertex, data type, should it be normalised, distance in bytes, offset from beginning of buffer

    glEnableVertexAttribArray(0);

    // Read and Create vertex and fragment shader
    GLuint shaderProgram;

    std::string vertexShaderSource = read_file("shaders/vertex.glsl");
    std::string fragmentShaderSource = read_file("shaders/fragment.glsl");
    const char* vertexShaderSourcePtr = vertexShaderSource.c_str();
    const char* fragmentShaderSourcePtr = fragmentShaderSource.c_str();

    GLuint vertex_shader_ID = glCreateShader(GL_VERTEX_SHADER);
    GLuint fragment_shader_ID = glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(vertex_shader_ID, 1, &vertexShaderSourcePtr, nullptr);
    glShaderSource(fragment_shader_ID, 1, &fragmentShaderSourcePtr, nullptr);

    glCompileShader(vertex_shader_ID);
    glCompileShader(fragment_shader_ID);

    testShaderCompilation(vertex_shader_ID);
    testShaderCompilation(fragment_shader_ID);

    shaderProgram = glCreateProgram();

    glAttachShader(shaderProgram, vertex_shader_ID);
    glAttachShader(shaderProgram, fragment_shader_ID);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertex_shader_ID); // delete the unnecessary source file stored in RAM.
    glDeleteShader(fragment_shader_ID);

    // Element 
    
    // Main rendering loop
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    GLuint colorLocation = glGetUniformLocation(shaderProgram, "triangle_col");
    GLuint transformLocation = glGetUniformLocation(shaderProgram, "transform");
    glm::mat4 transform(1.0f);
    transform = glm::rotate(transform, glm::radians(45.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    glm::mat4 identity_transform (1.0f);
    glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(identity_transform));

    while (!glfwWindowShouldClose(window)) { // if clicked x close if not keep running main loop
        glClear(GL_COLOR_BUFFER_BIT); // wipes previouse frame color buffer
        glUseProgram(shaderProgram);

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS){
            break;
        }
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS){
            glUniform4f(colorLocation, 1.0f, 0.0f, 0.0f, 1.0f);
        }
        else {
            glUniform4f(colorLocation, 0.0f, 0.0f, 0.0f, 1.0f);
        }

        if (glfwGetKey(window, GLFW_KEY_1) == GL_TRUE){
            glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(identity_transform));
            glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
        }
        else{
            glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(identity_transform));
        }
        
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        glfwSwapBuffers(window); // swaps hidden to visible buffer
        glfwPollEvents();
    }

    // Cleanup
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
