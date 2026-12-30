#type vertex
#version 460 core
layout (location = 0) in vec3 aPos;

void main()
{
    gl_Position = vec4(aPos.x, aPos.y, 0.0, 1.0); 
}

#type fragment
#version 460 core
out vec4 FragColor;

uniform float blend;
uniform vec4 ColorOrigin;
uniform vec4 ColorDestiny;

void main()
{
	FragColor = mix(ColorOrigin, ColorDestiny, blend);
} 