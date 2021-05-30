#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (triangles) in;
layout (line_strip, max_vertices = 6) out;

layout(set = 0, binding = 0) uniform scene_data{
    mat4 view;
    mat4 proj;
}ubo;

layout(set = 0, binding = 1) uniform trf_data{
    mat4 data;
}trf;

layout(location = 0) in vec3 geomNorm[3];

const float MAGNITUDE = 1.0;

void GenerateLine(int index)
{
    gl_Position = ubo.proj * gl_in[index].gl_Position;
    EmitVertex();
    gl_Position = ubo.proj * (gl_in[index].gl_Position + vec4(geomNorm[index], 0.0) * MAGNITUDE);
    EmitVertex();
    EndPrimitive();
}

void main() {
    GenerateLine(0); // first vertex normal
    GenerateLine(1); // second vertex normal
    GenerateLine(2); // third vertex normal
}