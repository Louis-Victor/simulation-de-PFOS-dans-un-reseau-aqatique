#ifndef GAME_H
#define GAME_H

#include <memory>

#include "Controller.h"
#include "glHelper.h"
#include <vector>

class Window;
class Scene;
class Renderer;
class Camera;
class GUI;
namespace FoodChain{
    class Simulation;
    class Visualizer;
}

class Game{
public:
    Game();
    ~Game();

    int run(int argc, char** argv);
	void setMouseType(MouseType mouseType);
	void setMouseSensitivity(float sensitivity);
	void setCursorMode(int mode);

private:
    void init();
    void loop();
    void handleInput();
    void update(float dt);
    void render();
    void teardown();
	void applyCursorMode();
	void drawGUI();

    // must be destroyed before glfwTerminate()
    std::unique_ptr<Window> _window;
    std::unique_ptr<Renderer> _renderer;
    std::unique_ptr<Scene>  _scene;

    // Plain state
    Camera     _camera;
    Controller _controller;
    Light      _light;
    float      _lastFrame = 0.0f;
	std::unique_ptr<GUI> _gui;
	bool saveData;
	std::string saveName;
	std::vector<double> pollutionJumps;

	std::unique_ptr<FoodChain::Simulation> _simulation;
	std::unique_ptr<FoodChain::Visualizer> _visualizer;

	// Définition des espèces, relations et conditions initiales.
	void initSimulation();

	// Export de l’historique.
	bool exportCSV(const std::string& filename) const;
};

#endif
