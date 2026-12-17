#ifndef SCENE_H
#define SCENE_H

#include <memory>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "glHelper.h"    // for Light

class Model;

struct SceneObject{
    Model*    model     = nullptr;
    glm::mat4 transform = glm::mat4(1.0f);
    float     shininess = 32.0f;
};

struct Scene{
    // SceneObject::model reste valide après réallocation de owned_models.
    std::vector<std::unique_ptr<Model>> owned_models;

    // Things to draw
    std::vector<SceneObject> objects;

    // Renderer utilise lights[0].
    std::vector<Light> lights;

    // std::vector<AABB> colliders;   // Phase 3

    Model* loadModel(const std::string& path);
    SceneObject& spawn(Model* model, const glm::mat4& transform = glm::mat4(1.0f));
};

#endif
