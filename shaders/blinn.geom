#version 450
#extension GL_ARB_separate_shader_objects : enable


layout (triangles) in;
layout (triangle_strip, max_vertices = 3) out;
const float MAGNITUDE = 0.2;

layout(location = 0) in vec3 geomPos[3];
layout(location = 1) in vec3 geomColor[3];
layout(location = 2) in vec3 geomNorm[3];
layout(location = 3) in vec2 geomTexCoord[3];

layout(location = 0) out vec3 fragPos;
layout(location = 1) out vec3 fragColor;
layout(location = 2) flat out vec3 fragNorm;
layout(location = 3) out vec2 fragTexCoord;

vec3 GetNormal()
{
   vec3 a = vec3(gl_in[0].gl_Position) - vec3(gl_in[1].gl_Position);
   vec3 b = vec3(gl_in[2].gl_Position) - vec3(gl_in[1].gl_Position);
   return normalize(cross(a, b));
}

vec4 explode(vec4 position, vec3 normal)
{
    float magnitude = 1.0;
    vec3 direction = normal * (0.5) * magnitude; 
    return position;// + vec4(direction, 0.0);
} 

void main() {    
    vec3 normal = GetNormal();

    gl_Position = explode(gl_in[0].gl_Position, normal);
    fragPos = vec3(explode(vec4(geomPos[0],1), geomNorm[0]));
    fragColor = geomColor[0];
    fragNorm = geomNorm[0];
    fragTexCoord = geomTexCoord[0];
    EmitVertex();
    gl_Position = explode(gl_in[1].gl_Position, normal);
    fragPos = vec3(explode(vec4(geomPos[1],1), geomNorm[1]));
    fragColor = geomColor[1];
    fragNorm = geomNorm[1];
    fragTexCoord = geomTexCoord[1];
    EmitVertex();
    gl_Position = explode(gl_in[2].gl_Position, normal);
    fragPos = vec3(explode(vec4(geomPos[2],1), geomNorm[2]));
    fragColor = geomColor[2];
    fragNorm = geomNorm[2];
    fragTexCoord = geomTexCoord[2];
    EmitVertex();
    EndPrimitive();
}  