#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(set = 0, binding = 0) uniform scene_data{
    mat4 view;
    mat4 proj;
}ubo;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inColor;

layout(location = 0) out vec3 fragPos;
layout(location = 1) out vec3 fragColor;

void main() {
    fragPos = inPosition;
    fragColor = inColor;
    gl_Position = ubo.proj * ubo.view * vec4(fragPos,1.0);
    if(true){
        gl_PointSize = 10.0;
    }
}