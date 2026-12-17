#ifndef RENDERER_H
#define RENDERER_H

#include <memory>
#include <vector>
#include "DynamicMesh.h"
#include <glm/glm.hpp>

class Shader;
class Model;
class Camera;
class Framebuffer;
struct Scene;

class Renderer{
public:
    Renderer();
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void draw(Scene& scene, Camera& camera);
    void draw(Framebuffer& target, Camera& camera, const DynamicMesh& mesh, const std::vector<DrawRange>& ranges, const glm::vec4& clearColor = glm::vec4(.045f,.06f,.08f,1.f));

private:
    void beginFrame(Camera& camera);
    void drawModel(Model& model, const glm::mat4& modelMatrix, float shininess);

    std::unique_ptr<Shader> _shader;
    std::unique_ptr<Shader> _coloredShader;
};

#endif
