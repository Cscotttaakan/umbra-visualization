#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(set = 0, binding = 0) uniform scene_data{
    mat4 view;
    mat4 proj;
}ubo;

layout(set = 0, binding = 1) uniform trf_data{
    mat4 data;
}trf;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNorm;
layout(location = 2) in vec3 inColor;
layout(location = 3) in vec2 inTexCoord;

layout(location = 0) out vec3 geomNorm;

void main() {
    mat4 view_model_mat = ubo.view * trf.data;
    geomNorm = normalize(mat3(transpose(inverse(view_model_mat))) * inNorm);
    gl_Position = view_model_mat * vec4(inPosition,1.0);
}