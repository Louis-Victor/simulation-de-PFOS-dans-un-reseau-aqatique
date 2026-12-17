#include "Game.h"
#include <stdexcept>
#include <iostream>
#include <fstream>
#include <string>
#include <cmath>
#include <utility>
#include <algorithm>
#include "stb_image.h"

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "glHelper.h"
#include "Window.h"
#include "Controller.h"
#include "Model.h"
#include "Scene.h"
#include "Camera.h"

#include "Renderer.h"

// IMGUI
#include "GUI.h"
#include "imgui.h"
/*
 * #include "imgui_impl_opengl3.h"
 * #include "imgui_impl_glfw.h"
 */

#include "Simulation.h"
#include "RateSlider.h"
#include "Visualizer.h"

#include "string"
#include <iomanip>
#include <limits>
#include <locale>
#include <filesystem>

using namespace std;

Game::Game()  = default;
Game::~Game() = default;

int Game::run(int argc, char** argv){
	saveData = false;
	saveName = "data.csv";
	for(size_t i = 0; i<(size_t)argc; i++){
		if((string)argv[i]=="--save"){
			saveData = true; 
		}else if((string)argv[i]=="--name"){
			if((int)i + 1 >= argc){
                std::cerr << "Error: --name requires a filename.\n";
                return 1;
            }
			saveName = (string)argv[++i];
			if(std::filesystem::path(saveName).extension() != ".csv") saveName += ".csv";

		}
	}
	if(saveData){
		cout << "Data save on\n";
	}else cout << "Data will not be saved, pass --save to save data\n";

    _width  = 1280;
    _height = 800;
    stbi_set_flip_vertically_on_load(true);

    if(!setUpGL()){ cout << "FAILED INIT\n"; return 1; }

    init();
    loop();
	if(saveData) exportCSV(saveName);
    teardown();

    cout << "Closing GLFW\n";
    glfwTerminate();
    return 0;
}

void Game::init(){
    _window = std::make_unique<Window>((float)_width, (float)_height, "Réseau trophique aquatique");
    if(!_window->getWindow()) return;

    glfwSetCursorPosCallback(_window->getWindow(), mouse_callback);
    glfwSetInputMode(_window->getWindow(), GLFW_CURSOR, GLFW_CURSOR_NORMAL);

    if(glewInit() != GLEW_OK){ cerr << "GLEW fail\n"; return; }
    std::cout << "OpenGL: " << glGetString(GL_VERSION) << std::endl;

	// IMGUI
	_gui = std::make_unique<GUI>(_window.get());

    int fbWidth = 0, fbHeight = 0;
    glfwGetFramebufferSize(_window->getWindow(), &fbWidth, &fbHeight);
    if(fbWidth > 0 && fbHeight > 0)
        framebuffer_size_callback(_window->getWindow(), fbWidth, fbHeight);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    _renderer = std::make_unique<Renderer>();
    _scene    = std::make_unique<Scene>();
    _controller.setCamera(&_camera);
    _controller.setMouseType(MouseType::panParallelToGround);
	_controller.setMoveTarget(glm::vec3(0.0f,3.0f,6.0f));
	_controller.centerToTarget();
	applyCursorMode();

	initSimulation();
	_visualizer = std::make_unique<FoodChain::Visualizer>();

    _lastFrame = (float)glfwGetTime();
}

void Game::loop(){
    while(!glfwWindowShouldClose(_window->getWindow())){

        float now = (float)glfwGetTime();
        float dt = now - _lastFrame;
        _lastFrame = now;

        glfwPollEvents();

        _gui->beginFrame();

        handleInput();

        if(glfwWindowShouldClose(_window->getWindow())){
            _gui->cancelFrame();
            break;
        }

        drawGUI();

        update(dt);

        _visualizer->draw(*_simulation, *_renderer);

        render();

        _gui->endFrame();

        glfwSwapBuffers(_window->getWindow());
    }
}

void Game::handleInput(){
    if(_window->getInput(GLFW_KEY_ESCAPE) == GLFW_PRESS){
        _window->close();
    }
}

void Game::update(float dt){
	if(!_gui->wantsKeyboard())
		_controller.processInput(*_window, dt);

	if(!_gui->wantsMouse())
		_controller.processMouse(*_window, dt);
    else{
        xoffset = 0.0f;
        yoffset = 0.0f;
    }

	_simulation->update(dt);
}

void Game::render(){
	_renderer->draw(*_scene, _camera);
}

void Game::teardown(){
    _visualizer.reset();

    _simulation.reset();

    _gui.reset();
    _scene.reset();
    _renderer.reset();
    _window.reset();
}

void Game::setMouseType(MouseType mouseType){
	_controller.setMouseType(mouseType);
	applyCursorMode();
}

void Game::setMouseSensitivity(float sensitivity){
	_controller.setSensitivity(sensitivity);
}

void Game::applyCursorMode(){
	if(!_window) return;
	int mode;
	switch(_controller.getMouseType()){
		case MouseType::fps:
			mode = GLFW_CURSOR_DISABLED;
			break;
		case MouseType::pan:
			mode = GLFW_CURSOR_NORMAL;
			break;
		case MouseType::panParallelToGround:
			mode = GLFW_CURSOR_NORMAL;
			break;
	}
    _window->setCursorMode(mode);
}

void Game::setCursorMode(int mode){
	_window->setCursorMode(mode);
}

void Game::drawGUI(){
    auto& sim = *_simulation;

    if(ImGui::Begin("Simulation")){

        ImGui::Text("Temps : %.3f", sim.getTime());

        // Lecture et pause
        if(ImGui::Button( sim.isPaused() ? "Démarrer" : "Pause")){
            sim.setPaused(!sim.isPaused());
        }

        ImGui::SameLine();

        ImGui::BeginDisabled(!sim.isPaused());

        if(ImGui::Button("Avancer d'un pas"))sim.step();

        ImGui::EndDisabled();

        ImGui::SameLine();

		if(ImGui::Button("Réinitialiser")){
			sim.reset();
			pollutionJumps.clear();
		}

        ImGui::Separator();

        // Vitesse de simulation
        float speed = static_cast<float>(sim.getSpeed());

        if(ImGui::SliderFloat("Vitesse", &speed, 0.1f, 20.0f)){
            sim.setSpeed(speed);
        }

        // Pas de temps
        double h = sim.getTimeStep();

        if(ImGui::InputDouble("Pas de temps", &h, 0.001, 0.01, "%.5f")){
            if(std::isfinite(h) && h > 0.0)
                sim.setTimeStep(h);
        }

        ImGui::Text("Échantillons : %zu", sim.getHistory().size());

        if(!sim.getError().empty()){
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, .35f, .35f, 1.f));
            ImGui::TextWrapped("%s", sim.getError().c_str());
            ImGui::PopStyleColor();
        }

        ImGui::Separator();

		double pollution = sim.getWaterConcentration();

		if(FoodChain::rateSlider("Concentration du polluant dans l'eau", pollution, 1.0, false)){
			if(pollution != sim.getWaterConcentration()){
				pollutionJumps.push_back(sim.getTime());
				sim.setWaterConcentration(pollution);
			}
		}

        /*
         * if (halfLife == 0.0)
         *     ImGui::TextWrapped("Demi-vie nulle : concentration constante.");
         * else
         *     ImGui::TextWrapped("La concentration est divisée par deux toutes les %.3f unités de temps simulé.", halfLife);
         * ImGui::Separator();
         */

        /*
         * const auto& x = sim.getState();
         * const auto& model = sim.getModel();
         * const auto& parameters = model.environment.parameters;
         * if (!parameters.empty() && ImGui::CollapsingHeader(
         *         "Paramètres des fonctions de taux", ImGuiTreeNodeFlags_DefaultOpen)) {
         *     for (std::size_t k = 0; k < parameters.size(); ++k) {
         *         ImGui::PushID(static_cast<int>(k));
         *         double value = parameters[k].value;
         *         if (FoodChain::rateSlider(parameters[k].label.c_str(), value,
         *                 parameters[k].maximum, parameters[k].logarithmic))
         *             sim.setParameter(k, value);
         *         ImGui::PopID();
         *     }
         * }
         * ImGui::Separator();
         */

        /*
         * for (std::size_t i = 0; i < x.size(); ++i) {
         *     ImGui::PushID(static_cast<int>(i));
         *     ImGui::TextUnformatted(model.species[i].name.c_str());
         *     ImGui::Text("Population : %.4f", x.E[i]);
         *     ImGui::Text("Toxines : %.4f", x.T[i]);
         *     if (x.E[i] > 0.0)
         *         ImGui::Text("Toxines par individu : %.4f", x.concentration(i));
         *     else
         *         ImGui::TextUnformatted("Toxines par individu : indéfinies");
         *     try {
         *         const auto r = model.rates(i, x);
         *         ImGui::Text("Natalité : %.4f", r.b);
         *         ImGui::Text("Mortalité : %.4f", r.d);
         *         ImGui::Text("Absorption par individu : %.4f", r.gamma);
         *         ImGui::Text("Élimination : %.4f", r.mu);
         *     } catch (const std::exception& e) {
         *         ImGui::TextWrapped("%s", e.what());
         *     }
         *     ImGui::Separator();
         *     ImGui::PopID();
         * }
         */
    }
    ImGui::End();
}

bool Game::exportCSV(const std::string& filename) const{
    if(!_simulation)
        return false;

    const auto& sim = *_simulation;
    const auto& model = sim.getModel();
    const auto& history = sim.getHistory();
    const auto& initial = sim.getInitialState();

    std::ofstream file(filename);

    if(!file.is_open()){
        std::cerr << "Impossible d'ouvrir " << filename << '\n';
        return false;
    }

    // Point décimal dans le CSV.
    file.imbue(std::locale::classic());

    // Précision maximale des double.
    file << std::setprecision(std::numeric_limits<double>::max_digits10);

	file << "t,pollution_jump";

    for(const auto& species : model.species){
        file << ",\"E_" << species.name << "\""
             << ",\"T_" << species.name << "\""
             << ",\"C_" << species.name << "\""
             << ",\"Erel_" << species.name << "\"";
    }

    file << '\n';

    for(const auto& sample : history){
			const auto& X = sample.state;
			const bool jump = std::binary_search( pollutionJumps.begin(), pollutionJumps.end(),	sample.time	);

		file << sample.time << ',' << (jump ? 1 : 0);

        for(std::size_t i = 0; i < X.size(); ++i){
            const double E = X.E[i];
            const double T = X.T[i];

            file << ',' << E;
            file << ',' << T;

            // Concentration massique.
            file << ',';

            if(E > 0.0)
                file << T / E;

            // Biomasse relative.
            file << ',';

            if(initial.E[i] > 0.0)
                file << E / initial.E[i];
        }

        file << '\n';
    }

    file.close();

    if(!file){
        std::cerr << "Erreur lors de l'exportation CSV.\n";
        return false;
    }

    std::cout << history.size()
              << " échantillons exportés dans "
              << filename << '\n';

    return true;
}

void Game::initSimulation(){
    using namespace FoodChain;
    FoodChain::Model model;
    model.environment.waterConcentration = 0.0;

    const std::vector<std::string> names = {
        "Phyto Plancton", "Crevette", "Truite Arc-en-Ciel"
    };

	// Natalité naturelle
	const double birth[] = {0.9+0.2, 0.5, 0.1};

	// Mortalité naturelle
	const double death[] = {
		0.2,
		0.5+0.44997639993,
		0.1+0.35153230552075077
	};

	// Absorption des toxines
	const double alpha[] = {0.5, 0.3, 0.1};

	// Élimination des toxines
	const double elimination[] = {0.45, 0.45, 0.45};

	// Sensibilité de la mortalité aux toxines
	const double deathRate[] = {0.03, 0.04, 0.05};

	// Sensibilité de la natalité aux toxines
	const double birthRate[] = {0.02, 0.04, 0.085};

	// Compétition intraspécifique
	const double competition[] = {0.0005, 0.0000005, 0.0000000001};

    for(std::size_t i = 0; i < names.size(); ++i){
		Species s;
        s.name = names[i];
		s.b = [i,b=birth[i],br=birthRate[i]](const State& X, const Environment& env){
				const double C = X.concentration(i);

				return b * std::exp(-br * C / 10.0);
			};

		s.d = [i,d=death[i],dr=deathRate[i],k=competition[i]](const State& X, const Environment& env){
				const double C = X.concentration(i);

				return d * (1.0 + 10.0 * std::expm1(dr * C / 10.0))
					   + k * X.E[i];
			};
        s.gamma = [a=alpha[i]](const State&, const Environment& env){
            return a * env.waterConcentration;
        };
        s.mu = constant(elimination[i]);
        model.species.push_back(std::move(s));
    }

    auto addRelation = [&](std::size_t i, std::size_t j, double c, double eta, double tau){
        const std::size_t k = 4*j;
        Relation edge;
        edge.prey = i;
        edge.predator = j;
        edge.c = [j,k,c](const State& X, const Environment& env){
            return c;
        };
        edge.eta = [j,k,eta](const State& X, const Environment& env){
            return eta;
        };
        edge.tau = constant(tau);
        model.relations.push_back(std::move(edge));
    };
	const double eta12 = 0.078845607;
	const double eta23 = 0.194444;
	const double eta13 = eta12 * eta23;
	addRelation(0,1,0.03995,eta12,0.7);
	addRelation(0,2,0.0005,eta13,0.7);
	addRelation(1,2,0.09,eta23,0.7);

    State x(model.species.size());
    x.E = {200.0, 20.0, 2.0};
    //x.E = {200.0+10.0, 20.0+10.0, 2.0};
    x.T = {0.0, 0.0, 0.0};
    _simulation = std::make_unique<Simulation>(model, x);

	_simulation->setWaterHalfLife(41.0);//*365.25/60.0);
}
