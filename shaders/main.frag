#version 330 core
in vec2 TexCoords;
in vec3 Normal;
in vec3 FragPos;

out vec4 FragColor;

struct Material {
    float shininess;
};
uniform Material material;

struct Light {
    vec3 position;
    vec3 ambiant;
    vec3 diffuse;
    vec3 specular;
    vec3 attenuation;
};
uniform Light light;

uniform vec3 camPos;
uniform sampler2D texture_diffuse1;
uniform sampler2D texture_specular1;

void main() {
    // Ambient
    vec3 ambient = light.ambiant * vec3(texture(texture_diffuse1, TexCoords));

    // Diffuse
    vec3  norm     = normalize(Normal);
    vec3  lightDir = normalize(light.position - FragPos);
    float diff     = max(dot(norm, lightDir), 0.0);
    vec3  diffuse  = diff * light.diffuse * vec3(texture(texture_diffuse1, TexCoords));

    // Specular (Phong)
    vec3  viewDir    = normalize(camPos - FragPos);
    vec3  reflectDir = reflect(-lightDir, norm);
    float spec       = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    vec3  specular   = spec * light.specular * vec3(texture(texture_specular1, TexCoords));

    // Inverse-square attenuation
    float dist = length(light.position - FragPos);
    float att  = 1.0 / (light.attenuation.x
                      + light.attenuation.y * dist
                      + light.attenuation.z * dist * dist);

    FragColor = vec4(att * (ambient + diffuse + specular), 1.0);
}
