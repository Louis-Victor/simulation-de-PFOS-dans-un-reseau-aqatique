#include "DynamicMesh.h"
#include <cstddef>
#include <limits>
#include <stdexcept>

DynamicMesh::DynamicMesh(){
    GLint vao, buffer;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &buffer);
    glGenVertexArrays(1, &_vao);
    glGenBuffers(1, &_vbo);
    glBindVertexArray(_vao);
    glBindBuffer(GL_ARRAY_BUFFER, _vbo);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(ColoredVertex), reinterpret_cast<void*>(offsetof(ColoredVertex, x)));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(ColoredVertex), reinterpret_cast<void*>(offsetof(ColoredVertex, r)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
}

DynamicMesh::~DynamicMesh(){
    glDeleteBuffers(1, &_vbo);
    glDeleteVertexArrays(1, &_vao);
}

void DynamicMesh::upload(const std::vector<ColoredVertex>& vertices){
    if(vertices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max()))
        throw std::length_error("Trop de sommets");
    GLint buffer;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &buffer);
    glBindBuffer(GL_ARRAY_BUFFER, _vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(ColoredVertex), vertices.data(), GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    _count = static_cast<GLsizei>(vertices.size());
}

void DynamicMesh::draw(const DrawRange& range) const{
    if(range.first < 0 || range.count < 0 || range.first > _count || range.count > _count - range.first)
        throw std::out_of_range("Plage de sommets invalide");
    GLint vao;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    glBindVertexArray(_vao);
    glDrawArrays(range.mode, range.first, range.count);
    glBindVertexArray(vao);
}
