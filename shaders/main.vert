#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

out vec2 TexCoords;
out vec3 Normal;
out vec3 FragPos;

uniform mat4 projMat;
uniform mat4 viewMat;
uniform mat4 modMat;
uniform mat4 normMat;

void main() {
    vec4 worldPos = modMat * vec4(aPos, 1.0);
    FragPos = vec3(worldPos);
    Normal  = normalize(mat3(normMat) * aNormal);
    TexCoords = aTexCoords;
    gl_Position = projMat * viewMat * worldPos;
}
