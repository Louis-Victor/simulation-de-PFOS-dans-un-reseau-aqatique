#ifndef __CONTROLLER__
#define __CONTROLLER__

#include <GL/glew.h>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <unordered_map>
// OpenGL Mathematics
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Window.h"
#include "Camera.h"

enum class Actions{
    forward,
    backward,
    left,
    right,
    yawR,
    yawL,
    pitchU,
    pitchD,
    run,
	reset
};

enum class MouseType{
	fps,
	pan,
	panParallelToGround
};
extern std::unordered_map<int, Actions> keyAction;

class Controller{
    private:
        Camera* _camera;
        float _speed, _sensitivity;
        bool _invertY;
		MouseType _mouseType;
		glm::vec3 _moveTarget;
		glm::vec3 _lookTarget;
        
    public:
        Controller();
        Controller(Camera* camera);
        Controller(Camera* camera, MouseType mouseType);
        void setCamera(Camera* camera);
        bool setSpeed(float speed);
        bool setSensitivity(float sensitivity);
        bool setInvertY(bool invertY);
        bool toggleInvY();
        void processInput(const Window& window, float deltaTime);
        void processMouse(const Window& window, float deltaTime);
		void setMouseType(const MouseType mouseType);
		MouseType getMouseType() const;

		void centerToTarget();
		void setMoveTarget(const glm::vec3& target);
		void setLookTarget(const glm::vec3& target);

};
#endif
