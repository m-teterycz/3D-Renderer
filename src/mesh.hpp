#pragma once
#include <glad/gl.h>
#include <vector>

class Mesh{
    private:
        GLuint VAO;
        GLuint VBO;
        GLuint EBO;
        GLsizei indexCount;

        GLuint createVAO();
        GLuint createVBO(const std::vector<float> &vertices);
        GLuint createEBO(const std::vector<unsigned int> &indices);
    public:
        Mesh(
            const std::vector<float>& vertices,
            const std::vector<unsigned int>& indices
        );
        ~Mesh();
        void draw();
};