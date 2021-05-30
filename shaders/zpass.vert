#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(set = 0, binding = 0) uniform shadow_data{
    mat4 view_proj;
}shadow_ubo;

layout(set = 0, binding = 1) uniform trf_data{
    mat4 data;
}trf;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNorm;
layout(location = 2) in vec3 inColor;
layout(location = 3) in vec2 inTexCoord;

void main() {
    gl_Position = shadow_ubo.view_proj * trf.data * vec4(inPosition,1.0);
}