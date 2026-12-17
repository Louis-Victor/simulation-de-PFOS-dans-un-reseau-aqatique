#version 330 core
layout (location = 0) in vec3 apos;

uniform mat4 projMat;
uniform mat4 viewMat;
uniform mat4 modMat;

void main(){
    gl_Position = projMat*viewMat*modMat*vec4(apos.x, apos.y, apos.z, 1.0f);
}
