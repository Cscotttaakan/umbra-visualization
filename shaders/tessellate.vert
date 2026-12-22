#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (location = 0 ) in vec3 VertexPosition;
void main()
{
 gl_Position = vec4(VertexPosition, 1.0);
}