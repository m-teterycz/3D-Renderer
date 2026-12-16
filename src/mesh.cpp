#include <glad/gl.h>
#include "mesh.hpp"

Mesh::Mesh(const std::vector<float> &vertices, const std::vector<unsigned int> &indices){
    indexCount = static_cast<GLsizei>(indices.size());
    Mesh::VBO = createVBO(vertices);
    Mesh::VAO = createVAO();
    Mesh::EBO = createEBO(indices);
}

Mesh::~Mesh(){
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
}

GLuint Mesh::createVBO(const std::vector<float> &vertices){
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

GLuint Mesh::createVAO(){
    GLuint VAO;
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, Mesh::VBO);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));

    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    return VAO;
}

GLuint Mesh::createEBO(const std::vector<unsigned int> &indices){
    GLuint EBO;
    glGenBuffers(1, &EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    return EBO;
}

void Mesh::draw(){
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, Mesh::indexCount, GL_UNSIGNED_INT, nullptr);
}