#ifndef DYNAMIC_MESH_H
#define DYNAMIC_MESH_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>

struct ColoredVertex{
    float x, y, z;
    float r, g, b, a;
};

struct DrawRange{
    GLenum mode;
    GLint first;
    GLsizei count;
    bool depthWrite = true;
    float pointSize = 1.0f;
};

// Non-indexed, dynamically updated colored geometry.
class DynamicMesh{
public:
    DynamicMesh();
    ~DynamicMesh();
    DynamicMesh(const DynamicMesh&) = delete;
    DynamicMesh& operator=(const DynamicMesh&) = delete;

    void upload(const std::vector<ColoredVertex>& vertices);
    void draw(const DrawRange& range) const;

private:
    GLuint _vao = 0, _vbo = 0;
    GLsizei _count = 0;
};

#endif
