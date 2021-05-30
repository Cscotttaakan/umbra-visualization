#version 450
#extension GL_ARB_separate_shader_objects : enable

layout( vertices=16 ) out;
layout(set = 0, binding = 0) uniform tess_level{
    int level;
}tess_data;

void main()
{
 // Pass along the vertex position unmodified
 gl_out[gl_InvocationID].gl_Position =
 gl_in[gl_InvocationID].gl_Position;
 gl_TessLevelOuter[0] = float(tess_data.level);
 gl_TessLevelOuter[1] = float(tess_data.level);
 gl_TessLevelOuter[2] = float(tess_data.level);
 gl_TessLevelOuter[3] = float(tess_data.level);
 gl_TessLevelInner[0] = float(tess_data.level);
 gl_TessLevelInner[1] = float(tess_data.level);
}