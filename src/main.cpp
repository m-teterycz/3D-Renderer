
#include <glad/gl.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <iostream>

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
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

    // Main rendering loop
    while (!glfwWindowShouldClose(window)) { // if clicked x close if not keep running main loop

        glClearColor(0.1f, 0.15f, 0.25f, 1.0f); // clears whole scene to just one color
        glClear(GL_COLOR_BUFFER_BIT); // wipes previouse frame color buffer

        glfwSwapBuffers(window); // swaps hidden to visible buffer
        glfwPollEvents();
    }

    // Cleanup
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
