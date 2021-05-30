#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(set = 0, binding = 1) uniform light_data{
      vec3 eye_pos;
      vec3 light_pos;
      vec3 light_color;
}light_ubo;

layout(set = 0, binding = 2) uniform sampler2D tex_sampler;
layout(set = 0, binding = 5) uniform sampler2D shadow_sampler;

layout(location = 0) in vec3 fragPos;
layout(location = 1) in vec3 fragColor;
layout(location = 2) in vec3 fragNorm;
layout(location = 3) in vec2 fragTexCoord;
layout(location = 4) in vec4 fragShadowPos;

layout(location = 0) out vec4 outColor;

vec2 poissonDisk[4] = vec2[](
  vec2( -0.94201624, -0.39906216 ),
  vec2( 0.94558609, -0.76890725 ),
  vec2( -0.094184101, -0.92938870 ),
  vec2( 0.34495938, 0.29387760 )
);


float calc_shadow_weight(vec4 shadowCoord)
{

    vec4 sampleCoord = shadowCoord * 0.5 + 0.5;
	float shadow = 1.0;

	if ( shadowCoord.z > -1.0 && shadowCoord.z < 1.0 ) 
	{
    
        float dist = texture( shadow_sampler, sampleCoord.st ).r;
		if ( shadowCoord.w > 0.0 && dist < shadowCoord.z - 0.005 ) 
		{
			shadow = 0.0;
		}
	}

	return shadow;
}

void main() {
    vec4 sampler_color = texture(tex_sampler, fragTexCoord);
    // ambient
    float ambientStrength = 0.0;
    vec3 ambient = ambientStrength * light_ubo.light_color;
  	
    // diffuse 
    vec3 norm = normalize(fragNorm);
    vec3 lightDir = normalize(-light_ubo.light_pos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * light_ubo.light_color * sampler_color.rgb;
    
    // specular
    float specularStrength = 0.5;
    vec3 viewDir = normalize(light_ubo.eye_pos - fragPos);
    vec3 reflectDir = reflect(-lightDir, norm);  
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
    vec3 specular = specularStrength * spec * light_ubo.light_color;  
    float shadow = calc_shadow_weight(fragShadowPos / fragShadowPos.w);  
    vec3 result = (ambient + (shadow) * (diffuse + specular));
    outColor = vec4(result, 1.0);
}