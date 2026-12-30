// ParticleMesh.h
// Spontz Demogroup

#pragma once

#include "main.h"
#include "core/renderer/ShaderVars.h"
#include "core/renderer/VertexArray.h"

namespace Phoenix {

	class ParticleMesh
	{
	public:

		enum struct ParticleType : int32_t {
			None = 0,
			Emitter = 1,
			Shell = 2
		};

		// Attribute locations: see ParticleAttribute in VertexLayout.h
		struct Particle
		{
			ParticleType	Type;			// Particle Type
			int32_t			ID;				// Particle ID
			glm::vec3		InitPosition;	// Initial position (at ParticleAttribute::Position)
			glm::vec3		Randomness;		// Ramdomness
			glm::vec4		InitColor;		// Initial color (at ParticleAttribute::Color)
			float			Life;			// Life
		};

		ParticleMesh();
		~ParticleMesh();

		bool init(std::vector<Particle> const& Part);
		void render();
		void shutdown();
		float getMemUsedInMb() { return m_memUsed; };

	private:

		uint32_t		m_numParticles;
		Particle* m_particles = nullptr;
		SP_VertexArray	m_VertexArray;

		float			m_memUsed;					// Memory used (in Mb)
	};
}