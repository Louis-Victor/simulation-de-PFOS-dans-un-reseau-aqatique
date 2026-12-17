#include "Scene.h"
#include "Model.h"

Model* Scene::loadModel(const std::string& path){
    owned_models.push_back(std::make_unique<Model>(path));
    return owned_models.back().get();
}

SceneObject& Scene::spawn(Model* model, const glm::mat4& transform){
    objects.push_back(SceneObject{ model, transform, 32.0f });
    return objects.back();
}
