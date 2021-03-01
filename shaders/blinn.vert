#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(set = 0, binding = 0) uniform scene_data{
    mat4 model;
    mat4 view;
    mat4 proj;
}ubo;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNorm;
layout(location = 2) in vec3 inColor;
layout(location = 3) in vec2 inTexCoord;

layout(location = 0) out vec3 fragPos;
layout(location = 1) out vec3 fragColor;
layout(location = 2) out vec3 fragNorm;
layout(location = 3) out vec2 fragTexCoord;

void main() {
    fragPos = vec3(ubo.model * vec4(inPosition,1.0));
    fragNorm = mat3(transpose(inverse(ubo.model))) * inNorm;
    fragTexCoord = inTexCoord;
    fragColor = inColor;
    gl_Position = ubo.proj * ubo.view * vec4(fragPos,1.0);
}