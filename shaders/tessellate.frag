#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(set = 0, binding = 2) uniform light_data{
      vec3 eye_pos;
      vec3 light_pos;
      vec3 light_color;
}light_ubo;


layout(location = 0) in vec4 fragPos;
layout(location = 1) in vec3 fragNorm;

layout(location = 0) out vec4 outColor;

void main() {
    // ambient
    float ambientStrength = 0.0;
    vec3 ambient = ambientStrength * light_ubo.light_color;
  	
    // diffuse 
    vec3 norm = normalize(fragNorm);
    vec3 lightDir = normalize(-light_ubo.light_pos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * light_ubo.light_color;
    
    // specular
    float specularStrength = 0.5;
    vec3 viewDir = normalize(light_ubo.eye_pos - fragPos.xyz);
    vec3 reflectDir = reflect(-lightDir, norm);  
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
    vec3 specular = specularStrength * spec * light_ubo.light_color;
    vec3 result = (ambient + diffuse + specular);
    outColor = vec4(result, 1.0);
}