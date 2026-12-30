// Primitives.cpp
// Spontz Demogroup

#include "main.h"
#include "core/renderer/Primitives.h"

namespace Phoenix {

	namespace {
		// Computes the tangent basis of each triangle from its UVs, as Assimp does for models
		void computeTangents(std::vector<Vertex>& vertices)
		{
			for (size_t i = 0; i + 2 < vertices.size(); i += 3) {
				const glm::vec3 edge1 = vertices[i + 1].Position - vertices[i].Position;
				const glm::vec3 edge2 = vertices[i + 2].Position - vertices[i].Position;
				const glm::vec2 uv1 = vertices[i + 1].TexCoords - vertices[i].TexCoords;
				const glm::vec2 uv2 = vertices[i + 2].TexCoords - vertices[i].TexCoords;

				const float determinant = uv1.x * uv2.y - uv2.x * uv1.y;
				if (determinant == 0.0f)
					continue;

				const glm::vec3 tangent = glm::normalize((edge1 * uv2.y - edge2 * uv1.y) / determinant);
				const glm::vec3 bitangent = glm::normalize((edge2 * uv1.x - edge1 * uv2.x) / determinant);
				for (size_t corner = i; corner < i + 3; ++corner) {
					vertices[corner].Tangent = tangent;
					vertices[corner].Bitangent = bitangent;
				}
			}
		}

		Vertex makeVertex(const glm::vec3& position, const glm::vec3& normal, const glm::vec2& texCoords)
		{
			Vertex vertex;
			vertex.Position = position;
			vertex.Normal = normal;
			vertex.TexCoords = texCoords;
			return vertex;
		}
	}

	SP_VertexArray createVertexArray(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices)
	{
		auto vertexArray = std::make_shared<VertexArray>();

		auto vertexBuffer = std::make_shared<VertexBuffer>(vertices.data(), vertices.size() * sizeof(Vertex));
		vertexBuffer->SetLayout(standardVertexLayout());
		vertexArray->AddVertexBuffer(vertexBuffer);

		if (!indices.empty())
			vertexArray->SetIndexBuffer(std::make_shared<IndexBuffer>(indices.data(), static_cast<uint32_t>(indices.size())));

		vertexArray->unbind();
		return vertexArray;
	}

	std::vector<Vertex> createQuadVertices()
	{
		const glm::vec3 normal(0.0f, 0.0f, 1.0f);
		const Vertex topLeft = makeVertex({ -1, 1, 0 }, normal, { 0, 1 });
		const Vertex bottomLeft = makeVertex({ -1, -1, 0 }, normal, { 0, 0 });
		const Vertex bottomRight = makeVertex({ 1, -1, 0 }, normal, { 1, 0 });
		const Vertex topRight = makeVertex({ 1, 1, 0 }, normal, { 1, 1 });

		std::vector<Vertex> vertices = { topLeft, bottomLeft, bottomRight, topLeft, bottomRight, topRight };
		computeTangents(vertices);
		return vertices;
	}

	std::vector<Vertex> createCubeVertices(float halfSize)
	{
		// Position (as a sign) and UV of the six corners of each face
		struct Corner { float x, y, z, u, v; };
		struct Face { glm::vec3 normal; Corner corners[6]; };
		static constexpr Face faces[] = {
			{ { 0, 0, -1 }, { {-1,-1,-1, 0,0}, { 1,-1,-1, 1,0}, { 1, 1,-1, 1,1}, { 1, 1,-1, 1,1}, {-1, 1,-1, 0,1}, {-1,-1,-1, 0,0} } },
			{ { 0, 0,  1 }, { {-1,-1, 1, 0,0}, { 1,-1, 1, 1,0}, { 1, 1, 1, 1,1}, { 1, 1, 1, 1,1}, {-1, 1, 1, 0,1}, {-1,-1, 1, 0,0} } },
			{ {-1, 0,  0 }, { {-1, 1, 1, 1,0}, {-1, 1,-1, 1,1}, {-1,-1,-1, 0,1}, {-1,-1,-1, 0,1}, {-1,-1, 1, 0,0}, {-1, 1, 1, 1,0} } },
			{ { 1, 0,  0 }, { { 1, 1, 1, 1,0}, { 1, 1,-1, 1,1}, { 1,-1,-1, 0,1}, { 1,-1,-1, 0,1}, { 1,-1, 1, 0,0}, { 1, 1, 1, 1,0} } },
			{ { 0,-1,  0 }, { {-1,-1,-1, 0,1}, { 1,-1,-1, 1,1}, { 1,-1, 1, 1,0}, { 1,-1, 1, 1,0}, {-1,-1, 1, 0,0}, {-1,-1,-1, 0,1} } },
			{ { 0, 1,  0 }, { {-1, 1,-1, 0,1}, { 1, 1,-1, 1,1}, { 1, 1, 1, 1,0}, { 1, 1, 1, 1,0}, {-1, 1, 1, 0,0}, {-1, 1,-1, 0,1} } }
		};

		std::vector<Vertex> vertices;
		vertices.reserve(36);
		for (const auto& face : faces) {
			for (const auto& c : face.corners)
				vertices.emplace_back(makeVertex(glm::vec3(c.x, c.y, c.z) * halfSize, face.normal, { c.u, c.v }));
		}
		computeTangents(vertices);
		return vertices;
	}

}
