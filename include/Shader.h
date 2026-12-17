#ifndef __SHADER__
#define __SHADER__

#include <GL/glew.h>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
// OpenGL Mathematics
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "glHelper.h"

class Shader{
    private:
        unsigned int ID;

    public:
        Shader(const char** shaderList, const unsigned int shaderCount);
		Shader(const char* vertShader, const char* fragShader);
        // use shader
        void use();
        // uniform utils
        void setBool(const std::string& name, bool value) const;
        void setInt(const std::string& name, int value) const;
        void setFloat(const std::string& name, float value) const;
        void setMat4f(const std::string& name, const glm::mat4& value) const;
        void setVec2(const std::string& name, const glm::vec2& value) const;
        void setVec3(const std::string& name, const glm::vec3& value) const;
        void setLight(const Light& light) const;
        // get shader
        unsigned int get();

		~Shader();

		Shader(const Shader&) = delete;
		Shader& operator=(const Shader&) = delete;
};

#endif
