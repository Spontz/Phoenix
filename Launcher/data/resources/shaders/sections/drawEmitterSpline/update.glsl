#type vertex
#version 460 core

layout (location = 0) in vec3 Position;
layout (location = 2) in vec3 Velocity;
layout (location = 10) in float StartTime;
layout (location = 5) in vec3 InitVelocity;
layout (location = 1) in vec3 Color;

// Info sent to Transform Feedback Buffer
out vec3	o_Position;
out vec3	o_Velocity;
out float	o_StartTime;
out vec3	o_InitVelocity;
out vec3	o_Color;

uniform mat4 u_m4Model;
uniform float u_fDeltaTime;
uniform float u_fTime;
uniform vec3 u_v3Position;  // Particle emitter position
uniform vec3 u_v3Color;		// Particle emitter color

uniform vec3 u_v3Force;

uniform float u_fEmissionTime;
uniform float u_fParticleLifetime;
uniform float u_fRamndomness;

// Random direction with components in [-0.5, 0.5], different for every particle and emission
vec3 GetRandomDir()
{
	vec3 seed = vec3(float(gl_VertexID), u_fTime, 0.0);
	return fract(sin(vec3(dot(seed, vec3(127.1, 311.7, 74.7)), dot(seed, vec3(269.5, 183.3, 246.1)),
		dot(seed, vec3(113.5, 271.9, 124.6)))) * 43758.5453) - 0.5;
}

void main()
{

	vec4 P = vec4(Position.xyz, 1.0); // Need to be here for the compilation
    gl_Position = P;                    // Need to be here for the compilation

    o_Position = Position;			// Init the output variable
    o_Velocity = Velocity;			// Init the output variable
    o_StartTime = StartTime;		// Init the output variable
    o_InitVelocity = InitVelocity;	// Init the output variable
    o_Color = Color;				// Init the output variable
    if( u_fTime >= StartTime ) {   // Check if the particle is born
        float age = u_fTime - StartTime;   // Get the age of the particle
        if( age > u_fParticleLifetime ) {                 // Check if the particle is dead
            // The particle is past its lifetime, recycle.
            o_Position = u_v3Position;    // Reset position
			//o_Position = vec3(u_m4Model*vec4(u_v3Position, 1.0));
            o_Velocity = InitVelocity + u_fRamndomness*GetRandomDir();    // Reset velocity
            o_StartTime = u_fTime;        // Reset start time to actual time
			o_Color = u_v3Color;
         } 
         else 
         {
            // The particle is alive, update.
			o_Velocity += u_v3Force * u_fDeltaTime;    // Acceleration (gravity, wind...)
            o_Position += o_Velocity * u_fDeltaTime;   // Scale the translation by the time
         }
    }else{
        o_Position = u_v3Position;         // Set position (for world space)
		//o_Position = vec3(u_m4Model*vec4(u_v3Position, 1.0));
		o_Velocity = InitVelocity + u_fRamndomness*GetRandomDir();	// Direction at birth
    }
}

#type fragment
#version 460 core

void main()
{

}