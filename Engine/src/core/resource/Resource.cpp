// Resource.cpp
// Spontz Demogroup

#include "main.h"

#include "resource.h"
#include "core/renderer/Primitives.h"

namespace Phoenix {

	void Resource::loadAllResources()
	{
		Logger::info(LogLevel::low, "Start loading engine internal resources");
		// Load Objects
		loadObjQuadFullscreen();
		loadObjSkybox();
		loadObjCube();
		// Load floor
		loadFloor();
		// Load Axis Line
		loadAxisLine();
		// Load Shaders
		loadShaders();
		// Load Textures
		loadTexSpontz();
		// Load Lights
		loadLights();
		Logger::info(LogLevel::low, "End loading engine internal resources");
	}

	void Resource::unloadAllResources()
	{
		// Vertex Array Objects
		m_spQuadFullScreen.reset();
		m_spSkybox.reset();
		m_spCube.reset();
		m_spGrid.reset();
		m_spAxisLine.reset();

		// Textures
		m_spTVImage.reset();

		// Shaders
		m_spShdrQuadTex.reset();
		m_spShdrQuadDepth.reset();
		m_spShdrQuadTexAlpha.reset();
		m_spShdrQuadTexModel.reset();
		m_spShdrQuadTexPVM.reset();
		m_spShdrQuadTexVFlipModel.reset();
		m_spShdrSkybox.reset();
		m_spShdrObjColor.reset();
		m_spShdrGrid.reset();
	}

	Resource::Resource()
		:
		m_demo(*DEMO),
		m_floorSize(10.0f),
		m_floorSlices(10)
	{
	}

	Resource::~Resource()
	{
		unloadAllResources();
	}


	void Resource::loadObjQuadFullscreen()
	{
		m_spQuadFullScreen = createVertexArray(createQuadVertices());
	}

	void Resource::loadObjSkybox()
	{
		// The skybox shader uses the positions as cubemap directions
		m_spSkybox = createVertexArray(createCubeVertices(1.0f));
	}

	void Resource::loadObjCube()
	{
		m_spCube = createVertexArray(createCubeVertices(0.5f));
	}

	void Resource::loadShaders()
	{
		m_spShdrQuadTex = m_demo.m_shaderManager.addShader(m_demo.m_dataFolder + "/resources/shaders/basic/QuadTex.glsl");
		m_spShdrQuadDepth = m_demo.m_shaderManager.addShader(m_demo.m_dataFolder + "/resources/shaders/basic/QuadDepth.glsl");
		m_spShdrQuadTexAlpha = m_demo.m_shaderManager.addShader(m_demo.m_dataFolder + "/resources/shaders/basic/QuadTexAlpha.glsl");
		m_spShdrQuadTexModel = m_demo.m_shaderManager.addShader(m_demo.m_dataFolder + "/resources/shaders/basic/QuadTexModel.glsl");
		m_spShdrQuadTexPVM = m_demo.m_shaderManager.addShader(m_demo.m_dataFolder + "/resources/shaders/basic/QuadTexPVM.glsl");
		m_spShdrQuadTexVFlipModel = m_demo.m_shaderManager.addShader(m_demo.m_dataFolder + "/resources/shaders/basic/QuadTexVFlipModel.glsl");
		m_spShdrSkybox = m_demo.m_shaderManager.addShader(m_demo.m_dataFolder + "/resources/shaders/skybox/skybox.glsl");
		m_spShdrObjColor = m_demo.m_shaderManager.addShader(m_demo.m_dataFolder + "/resources/shaders/basic/ObjColor.glsl");
		m_spShdrGrid = m_demo.m_shaderManager.addShader(m_demo.m_dataFolder + "/resources/shaders/basic/Grid.glsl");
	}

	void Resource::loadTexSpontz()
	{
		m_spTVImage = m_demo.m_textureManager.addTexture(m_demo.m_dataFolder + "/resources/textures/tv.jpg");
	}

	void Resource::loadLights()
	{
		m_demo.m_lightManager.addLight(LightType::SpotLight);
		m_demo.m_lightManager.addLight(LightType::SpotLight);
		m_demo.m_lightManager.addLight(LightType::PointLight);
		m_demo.m_lightManager.addLight(LightType::PointLight);
	}

	void Resource::loadFloor()
	{
		std::vector<glm::vec3> vertices;
		std::vector<uint32_t> indices;

		float start = 0;
		float step = 1.0f / static_cast<float>(m_floorSlices);


		vertices.reserve((m_floorSlices + 1) * 2);

		for (int j = 0; j <= m_floorSlices; ++j) {
			for (int i = 0; i <= m_floorSlices; ++i) {
				float x = m_floorSize * (start + static_cast<float>(i) * step);
				float y = 0;
				float z = m_floorSize * (start + static_cast<float>(j) * step);
				vertices.emplace_back(glm::vec3(x, y, z));
			}
		}

		indices.reserve((m_floorSlices * 2) * 8);

		for (int j = 0; j < m_floorSlices; ++j) {
			for (int i = 0; i < m_floorSlices; ++i) {

				int row1 = j * (m_floorSlices + 1);
				int row2 = (j + 1) * (m_floorSlices + 1);

				indices.emplace_back(row1 + i);
				indices.emplace_back(row1 + i + 1);
				indices.emplace_back(row1 + i + 1);
				indices.emplace_back(row2 + i + 1);

				indices.emplace_back(row2 + i + 1);
				indices.emplace_back(row2 + i);
				indices.emplace_back(row2 + i);
				indices.emplace_back(row1 + i);

			}
		}

		std::vector<Vertex> gridVertices(vertices.size());
		for (size_t i = 0; i < vertices.size(); ++i)
			gridVertices[i].Position = vertices[i];
		m_spGrid = createVertexArray(gridVertices, indices);
	}

	void Resource::loadAxisLine()
	{
		std::vector<Vertex> vertices(2);
		vertices[1].Position = glm::vec3(1, 0, 0);
		m_spAxisLine = createVertexArray(vertices, { 0, 1 });
	}

	void Resource::setQuadPlacement(const SP_Shader& spShader, const QuadPlacement& placement)
	{
		// A placed quad takes its proportions from the scale
		const float renderAspectRatio = placement.fullscreen
			? m_demo.m_Window->GetCurrentViewport().GetAspectRatio()
			: placement.scale.x / placement.scale.y;

		float xScale = 1.0f;
		float yScale = 1.0f;
		if (placement.fitToContent) {
			if (placement.contentAspectRatio > renderAspectRatio)
				yScale = renderAspectRatio / placement.contentAspectRatio;
			else
				xScale = placement.contentAspectRatio / renderAspectRatio;
		}
		if (placement.flipY)
			yScale = -yScale;

		glm::mat4 projection = glm::identity<glm::mat4>();
		glm::mat4 view = glm::identity<glm::mat4>();
		glm::mat4 model = glm::identity<glm::mat4>();

		if (!placement.fullscreen) {
			projection = m_demo.m_cameraManager.getActiveProjection();
			view = m_demo.m_cameraManager.getActiveView();

			model = glm::translate(model, placement.translation);
			model = glm::rotate(model, glm::radians(placement.rotation.x), glm::vec3(1, 0, 0));
			model = glm::rotate(model, glm::radians(placement.rotation.y), glm::vec3(0, 1, 0));
			model = glm::rotate(model, glm::radians(placement.rotation.z), glm::vec3(0, 0, 1));
			xScale *= placement.scale.x * renderAspectRatio;
			yScale *= placement.scale.y * renderAspectRatio;
		}
		model = glm::scale(model, glm::vec3(xScale, yScale, 0.0f));

		spShader->setValue("projection", projection);
		spShader->setValue("view", view);
		spShader->setValue("model", model);
	}

	// Draw a Quad with texture in full screen with alpha
	void Resource::drawQuadFS(SP_Texture spTexture, float alpha)
	{
		m_spShdrQuadTexAlpha->use();
		m_spShdrQuadTexAlpha->setValue("alpha", alpha);
		m_spShdrQuadTexAlpha->setValue("screenTexture", 0);
		spTexture->bind();

		drawQuadFS();
	}

	// Draw a Quad with a FBO in full screen
	void Resource::drawQuadFboFS(Fbo* fbo, GLuint attachment)
	{
		m_spShdrQuadTex->use();
		m_spShdrQuadTex->setValue("screenTexture", 0);
		fbo->bind_tex(0, attachment);

		drawQuadFS();
	}

	// Draw a Quad with a FBO in full screen
	void Resource::drawQuadEfxFboFS(int32_t efxFboNum, GLuint attachment)
	{
		m_spShdrQuadTex->use();
		m_spShdrQuadTex->setValue("screenTexture", 0);
		m_demo.m_efxBloomFbo.bind_tex(efxFboNum, 0, attachment);

		drawQuadFS();
	}

	// Draw a Quad in full screen. A texture can be specified and a model matrix
	void Resource::drawObjQuadTex(SP_Texture tex, glm::mat4 const* model)
	{
		m_spShdrQuadTexModel->use();
		m_spShdrQuadTexModel->setValue("model", *model);
		m_spShdrQuadTexModel->setValue("screenTexture", 0);
		tex->bind();

		drawQuadFS();
	}

	// Draw a Quad in full screen. A texture can be specified and the 3 matrix
	void Resource::drawObjQuadTex(
		SP_Texture spTex,
		glm::mat4 const* pProj,
		glm::mat4 const* pView,
		glm::mat4 const* pWorld
	)
	{
		m_spShdrQuadTexPVM->use();
		m_spShdrQuadTexPVM->setValue("projection", *pProj);
		m_spShdrQuadTexPVM->setValue("view", *pView);
		m_spShdrQuadTexPVM->setValue("model", *pWorld);
		m_spShdrQuadTexPVM->setValue("screenTexture", 0);
		spTex->bind();

		drawQuadFS();
	}

	// Draw a Quad with a FBO in full screen but no shader is called (needs a shader->use() call
	// before)
	void Resource::drawQuadFS()
	{
		m_spQuadFullScreen->bind();
		glDrawArrays(GL_TRIANGLES, 0, 6);// m_pQuadFullScreen->GetIndexBuffer()->GetCount());
		m_spQuadFullScreen->unbind();
	}

	void Resource::drawSkybox(SP_Cubemap cubemap)
	{
		m_spSkybox->bind();
		cubemap->bind();
		glDrawArrays(GL_TRIANGLES, 0, 36);
		m_spSkybox->unbind();
	}

	void Resource::drawCube()
	{
		m_spCube->bind();
		glDrawArrays(GL_TRIANGLES, 0, 36);
		m_spCube->unbind();
	}

	void Resource::drawGrid(glm::vec3 const& color, glm::mat4 const* MVP)
	{
		if (!m_spShdrGrid)
			return;

		glEnable(GL_DEPTH_TEST);
		m_spShdrGrid->use();
		m_spShdrGrid->setValue("MVP", *MVP);
		m_spShdrGrid->setValue("color", color);

		m_spGrid->bind();

		glDrawElements(GL_LINES, m_spGrid->getIndexBuffer()->GetCount(), GL_UNSIGNED_INT, NULL);
		m_spGrid->unbind();
	}

	void Resource::drawFloor()
	{
		glm::mat4 MVP;
		glm::mat4 VP;

		glm::mat4 projection = m_demo.m_cameraManager.getActiveProjection();
		glm::mat4 view = m_demo.m_cameraManager.getActiveView();

		VP = projection * view;

		glm::mat4 model = glm::mat4(1.0f);
		model = glm::translate(model, glm::vec3(-m_floorSize / 2.0f, -0.01f, -m_floorSize / 2.0f));
		MVP = VP * model;

		drawGrid(glm::vec3(0.2, 0.2, 0.2), &MVP);
	}

	void Resource::drawAxis(bool drawAxisX, bool drawAxisY, bool drawAxisZ)
	{
		glm::mat4 MVP;
		glm::mat4 VP;

		glm::mat4 projection = m_demo.m_cameraManager.getActiveProjection();
		glm::mat4 view = m_demo.m_cameraManager.getActiveView();

		VP = projection * view;

		glm::mat4 model = glm::mat4(1.0f);

		// X Axis
		if (drawAxisX)
		{
			MVP = VP * model;
			drawLine(glm::vec3(1, 0, 0), &MVP);
		}

		// Y Axis
		if (drawAxisY)
		{
			model = glm::mat4(1.0f);
			model = glm::rotate(model, glm::radians(90.0f), glm::vec3(0, 0, 1));
			MVP = VP * model;
			drawLine(glm::vec3(0, 1, 0), &MVP);
		}

		// Z Axis
		if (drawAxisZ)
		{
			model = glm::mat4(1.0f);
			model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(0, 1, 0));
			MVP = VP * model;
			drawLine(glm::vec3(0, 0, 1), &MVP);
		}
	}


	void Resource::drawLine(glm::vec3 const& color, glm::mat4 const* MVP)
	{
		if (!m_spShdrGrid)
			return;

		glEnable(GL_DEPTH_TEST);
		m_spShdrGrid->use();
		m_spShdrGrid->setValue("MVP", *MVP);
		m_spShdrGrid->setValue("color", color);

		m_spAxisLine->bind();

		glDrawElements(GL_LINES, m_spAxisLine->getIndexBuffer()->GetCount(), GL_UNSIGNED_INT, NULL);
		m_spAxisLine->unbind();
	}

}
