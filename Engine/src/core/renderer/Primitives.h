// Primitives.h
// Spontz Demogroup

#pragma once

#include "core/renderer/VertexArray.h"
#include "core/renderer/VertexLayout.h"

#include <vector>

namespace Phoenix {

	// Creates a vertex array with the standard layout. Without indices the vertices are drawn in order.
	SP_VertexArray createVertexArray(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices = {});

	// Two triangles covering [-1, 1] on the XY plane, facing +Z, with UV (0, 0) at the bottom left
	std::vector<Vertex> createQuadVertices();

	// Twelve triangles of a cube centered at the origin, each face with its own normal, UVs and tangents
	std::vector<Vertex> createCubeVertices(float halfSize);

}
