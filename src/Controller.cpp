#include <GL/glew.h>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <unordered_map>
#include <cmath>

#include  "glHelper.h"
#include "Window.h"
#include "Camera.h"
#include "Controller.h"
// OpenGL Mathematics
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

float runVal = 2.0f;

std::unordered_map<int, Actions> keyAction ={
    {'W', Actions::forward},
    {'A', Actions::left},
    {'S', Actions::backward},
    {'D', Actions::right},
    {GLFW_KEY_RIGHT,Actions::yawR},
    {GLFW_KEY_LEFT,Actions::yawL},
    {GLFW_KEY_UP,Actions::pitchU},
    {GLFW_KEY_DOWN,Actions::pitchD},
    {GLFW_KEY_LEFT_SHIFT,Actions::run},
	{GLFW_KEY_SPACE,Actions::reset}
};


Controller::Controller(){
	_camera = nullptr;
    _speed = 2.5f;
    _sensitivity = 1.0f;
    _invertY = false;
	_mouseType = MouseType::fps;
	_moveTarget = glm::vec3(0.0f,0.0f,3.0f);
	_lookTarget = glm::vec3(0.0f,0.0f,0.0f);
}

Controller::Controller(Camera* camera):Controller(){
    _camera = camera;
}

Controller::Controller(Camera* camera, MouseType mouseType):Controller(camera){
	_mouseType = mouseType;
}

void Controller::setCamera(Camera* camera){
    _camera = camera;
}


bool Controller::setSpeed(float speed){
    if(speed <= 0) return false;
    _speed = speed;
    return true;
}
bool Controller::setSensitivity(float sensitivity){
    if(sensitivity <= 0) return false;
    _sensitivity = sensitivity;
    return true;
}

bool Controller::setInvertY(bool invertY){
    _invertY = invertY;
    return _invertY;
}
bool Controller::toggleInvY(){
    _invertY = !_invertY;
    return _invertY;
}

void Controller::processInput(const Window& window, float deltaTime){
    for(const auto& [key, action] : keyAction){
        if(window.getInput(key) == GLFW_PRESS && key != GLFW_KEY_LEFT_SHIFT){
            switch(action){
                case Actions::forward:
                    _camera->move(deltaTime*_speed*glm::vec3(0.0f,0.0f,1.0f) * (window.getInput(GLFW_KEY_LEFT_SHIFT)== GLFW_PRESS? runVal:1.0f));
                    break;
                case Actions::backward:
                    _camera->move(deltaTime*_speed*glm::vec3(0.0f,0.0f,-1.0f) * (window.getInput(GLFW_KEY_LEFT_SHIFT)== GLFW_PRESS? runVal:1.0f));
                    break;
                case Actions::right:
                    _camera->move(deltaTime*_speed*glm::vec3(-1.0f,0.0f,0.0f) * (window.getInput(GLFW_KEY_LEFT_SHIFT)== GLFW_PRESS? runVal:1.0f));
                    break;
                case Actions::left:
                    _camera->move(deltaTime*_speed*glm::vec3(1.0f,0.0f,0.0f) * (window.getInput(GLFW_KEY_LEFT_SHIFT)== GLFW_PRESS? runVal:1.0f));
                    break;
                case Actions::yawR:
                    _camera->rotate(_sensitivity * (window.getInput(GLFW_KEY_LEFT_SHIFT)== GLFW_PRESS? runVal:1.0f),0);
                    break;
                case Actions::yawL:
                    _camera->rotate(-_sensitivity * (window.getInput(GLFW_KEY_LEFT_SHIFT)== GLFW_PRESS? runVal:1.0f),0);
                    break;
                case Actions::pitchU:
                    _camera->rotate(0,_sensitivity * (window.getInput(GLFW_KEY_LEFT_SHIFT)== GLFW_PRESS? runVal:1.0f) * (_invertY ? -1 : 1));
                    break;
                case Actions::pitchD:
                    _camera->rotate(0,-_sensitivity * (window.getInput(GLFW_KEY_LEFT_SHIFT)== GLFW_PRESS? runVal:1.0f) * (_invertY ? -1 : 1));
                    break;
                case Actions::run:
                    std::cout << "Error, run not supposed to enter switch\n";
                    break;
				case Actions::reset:
					centerToTarget();
					break;
            }
        } 
    }
}

void Controller::processMouse(const Window& window, float deltaTime){
	if(_mouseType == MouseType::fps){
		const float DEADZONE = 0.01f; // adjust as needed

		if(fabs(xoffset) < DEADZONE) xoffset = 0.0f;
		if(fabs(yoffset) < DEADZONE) yoffset = 0.0f;

		if( xoffset != 0.0f || yoffset != 0.0f){
			float yaw = xoffset * _sensitivity;
			float pitch = (_invertY ? -1:1) * yoffset * _sensitivity;
			//std::cout << "(" << yaw << ", " << pitch << ")\n";

			_camera->rotate(yaw,pitch);
		}

	}else if(_mouseType == MouseType::pan){
		bool lmb = window.getMouseButton(GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
		if(lmb && ( xoffset != 0.0f || yoffset != 0.0f )){
			/*
			 * std::cout << "Pan";
			 * std::cout << "\t(" << xoffset << ", " << yoffset << ")\n";
			 */
			_camera->move(xoffset * _sensitivity,yoffset * _sensitivity,0.0f);
		}
	}else if(_mouseType == MouseType::panParallelToGround){
		bool lmb = window.getMouseButton(GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
		bool rmb = window.getMouseButton(GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
		if(lmb && ( xoffset != 0.0f || yoffset != 0.0f )){
			_camera->panGround(xoffset * _sensitivity, -yoffset * _sensitivity);
		}else if(rmb && ( xoffset != 0.0f || yoffset != 0.0f )){
			float yaw   = xoffset;
			float pitch = (_invertY ? -1.0f : 1.0f) * yoffset;
			float dist  = glm::length(_camera->getPos() - _lookTarget);
			_camera->orbit(_lookTarget, yaw, pitch, dist);
		}

	}
	xoffset = 0.0f;
	yoffset = 0.0f;
}

void Controller::setMouseType(const MouseType mouseType){
	_mouseType = mouseType;
}

MouseType Controller::getMouseType() const{
	return _mouseType;
}

void Controller::centerToTarget(){
	_camera->moveTo(_moveTarget);
	_camera->lookAt(_lookTarget);
}

void Controller::setMoveTarget(const glm::vec3& target){
	_moveTarget = target;
}

void Controller::setLookTarget(const glm::vec3& target){
	_lookTarget = target;
}
