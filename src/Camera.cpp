#include <GL/glew.h>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include  "glHelper.h"
#include "Camera.h"
// OpenGL Mathematics
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

Camera::Camera(const glm::vec3& pos, const glm::vec3& target){
    _pos = pos;
    _target = target;

    _yaw = -90.0f;
    _pitch = 0.0f;

    glm::vec3 up(0.0f, 1.0f, 0.0f);
    _front = glm::normalize(_target-_pos);
    _right = glm::normalize(glm::cross(up,_front));
    _up = glm::cross(_front,_right);
    _hasChanged = true;
    
    _mode = CameraModes::relativeOrtho;
}

Camera::Camera(float x, float y, float z, const glm::vec3& target):Camera(glm::vec3(x,y,z),target){};

Camera::Camera(const glm::vec3& pos, float tx, float ty, float tz):Camera(pos,glm::vec3(tx,ty,tz)){};

Camera::Camera(float x, float y, float z, float tx, float ty, float tz):Camera(glm::vec3(x,y,z),glm::vec3(tx,ty,tz)){};

Camera::Camera(const glm::vec3& pos):Camera(pos, 0.0f, 0.0f, 0.0f){};

Camera::Camera(float x, float y, float z):Camera(glm::vec3(x,y,z)){};

Camera::Camera():Camera(0.0f, 0.0f, 3.0f, 0.0f, 0.0f, 0.0f){};

void Camera::setMode(CameraModes mode){
    _mode = mode;
}

glm::mat4& Camera::getViewMat(){
    if(_hasChanged){
        _hasChanged = false;
        _viewMat = glm::lookAt(_pos,_pos+_front,_up);
    }
    return _viewMat;
};

void Camera::move(float x, float y, float z){
    _hasChanged = true;
    if(_mode == CameraModes::relative){
        _pos += x*_right + y*_up + z*_front;
    }else if(_mode == CameraModes::relativeOrtho){
        // worldUp
        glm::vec3 wUp(0.0f,1.0f,0.0f);
        _pos += x*glm::normalize(_right - glm::dot(_right,wUp)*wUp) 
                + y*wUp
                + z*glm::normalize(_front - glm::dot(_front, wUp)*wUp);
    }
}
void Camera::moveAbsolute(float x, float y, float z){
	_hasChanged = true;
	_pos += glm::vec3(x,y,z);
}
void Camera::panGround(float right, float forward){
    glm::vec3 flatFront(_front.x, 0.0f, _front.z);
    float len = glm::length(flatFront);
    if(len < 1e-4f) return;
    flatFront /= len;

    _hasChanged = true;
    _pos += right * _right + forward * flatFront;
}
void Camera::move(const glm::vec3& shift){
    move(shift.x,shift.y,shift.z);
}

void Camera::moveTo(const glm::vec3& pos){
	_hasChanged = true;
	_pos = pos;
}

void Camera::lookAt(const glm::vec3& target){
	_hasChanged = true;
    glm::vec3 up(0.0f, 1.0f, 0.0f);
    _front = glm::normalize(target-_pos);
    _right = glm::normalize(glm::cross(up,_front));
    _up = glm::cross(_front,_right);

	_yaw   = glm::degrees(std::atan2(_front.z, _front.x));
    _pitch = glm::degrees(std::asin(glm::clamp(_front.y, -1.0f, 1.0f)));
    if(_pitch < -89.0f) _pitch = -89.0f;
    else if(_pitch > 89.0f) _pitch = 89.0f;
}

void Camera::rotate(float yaw, float pitch){
    _yaw += yaw;
    _pitch += pitch;
    if(_pitch < -89) _pitch = -89;
    else if(_pitch > 89) _pitch = 89;
    float yawRad = glm::radians(_yaw);
    float pitchRad = glm::radians(_pitch);

    _front.x = cos(yawRad) * cos(pitchRad);
    _front.y = sin(pitchRad);
    _front.z = sin(yawRad) * cos(pitchRad);
    _front = glm::normalize(_front);

    glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
    _right = glm::normalize(glm::cross(worldUp, _front));
    _up = glm::cross(_front, _right);

    _hasChanged = true;
}

void Camera::orbit(const glm::vec3& pivot, float yaw, float pitch, float distance){
    _yaw   += yaw;
    _pitch += pitch;
    if(_pitch < -89.0f) _pitch = -89.0f;
    else if(_pitch > 89.0f) _pitch = 89.0f;

    float yawRad   = glm::radians(_yaw);
    float pitchRad = glm::radians(_pitch);

    // Front is the direction from camera to pivot; recompute from angles
    _front.x = cos(yawRad) * cos(pitchRad);
    _front.y = sin(pitchRad);
    _front.z = sin(yawRad) * cos(pitchRad);
    _front = glm::normalize(_front);

    _pos = pivot - _front * distance;

    glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
    _right = glm::normalize(glm::cross(worldUp, _front));
    _up    = glm::cross(_front, _right);
    _hasChanged = true;
}

const glm::vec3& Camera::getPos() const{
    return _pos;
}

