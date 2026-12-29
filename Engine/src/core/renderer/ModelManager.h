// ModelManager.h
// Spontz Demogroup

#pragma once

#include "core/renderer/Model.h"

#include <filesystem>

namespace Phoenix {

	class ModelManager final {
		friend ImGuiLayer;
	public:
		SP_Model	addModel(std::string_view path);
		void		clear();

		// Reload a model already loaded if its folder has changed (should be enabled when working on slave mode)
		bool		m_forceLoad = false;

	private:
		std::vector<SP_Model> model;	// Model list
		std::vector<std::filesystem::file_time_type> m_modelTimes;	// Parallel to model
	};
}
