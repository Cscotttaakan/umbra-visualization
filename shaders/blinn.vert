#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(set = 0, binding = 0) uniform scene_data{
    mat4 view;
    mat4 proj;
}ubo;

layout(set = 0, binding = 4) uniform shadow_data{
    mat4 view_proj;
}shadow_ubo;

layout(set = 0, binding = 3) uniform trf_data{
    mat4 data;
}trf;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNorm;
layout(location = 2) in vec3 inColor;
layout(location = 3) in vec2 inTexCoord;

layout(location = 0) out vec3 fragPos;
layout(location = 1) out vec3 fragColor;
layout(location = 2) out vec3 fragNorm;
layout(location = 3) out vec2 fragTexCoord;
layout(location = 4) out vec4 fragShadowPos;

void main() {
    fragShadowPos = shadow_ubo.view_proj * trf.data * vec4(inPosition,1.0);
    fragPos = vec3(trf.data * vec4(inPosition,1.0));
    fragNorm = mat3(transpose(inverse(trf.data))) * inNorm;
    //fragPos = vec3(vec4(inPosition,1.0));
    //fragNorm = inNorm;
    fragTexCoord = inTexCoord;
    fragColor = inColor;
    gl_Position = ubo.proj * ubo.view * vec4(fragPos,1.0);
}