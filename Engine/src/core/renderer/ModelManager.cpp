// ModelManager.cpp
// Spontz Demogroup

#include "main.h"
#include "core/renderer/ModelManager.h"

namespace Phoenix {

	namespace {
		// Newest write time of the files next to the model, which includes its buffers and textures
		std::filesystem::file_time_type modelFolderTime(std::string_view path)
		{
			auto newest = std::filesystem::file_time_type::min();
			std::error_code ec;
			const auto folder = std::filesystem::path(path).parent_path();
			for (const auto& entry : std::filesystem::directory_iterator(folder, ec)) {
				const auto time = entry.last_write_time(ec);
				if (!ec)
					newest = std::max(newest, time);
			}
			return newest;
		}
	}

	// Adds a Model into the queue, returns the ID of the model added
	SP_Model ModelManager::addModel(std::string_view path) {
		SP_Model p_model;

		// check if Model is already loaded, then we just return the ID of our Model
		for (size_t i = 0; i < model.size(); i++) {
			if (model[i]->filepath.compare(path) != 0)
				continue;
			if (!m_forceLoad || m_modelTimes[i] == modelFolderTime(path))
				return model[i];

			// Changed on disk. Sections already using the old model keep it until they are reloaded.
			model.erase(model.begin() + i);
			m_modelTimes.erase(m_modelTimes.begin() + i);
			break;
		}

		// if we must load the model...
		SP_Model new_model = std::make_shared<Model>();
		if (new_model->Load(path)) {
			model.emplace_back(new_model);
			m_modelTimes.emplace_back(modelFolderTime(path));
			p_model = new_model;
			Logger::info(LogLevel::med, "Model {} [id: {}] loaded OK", path, model.size() - 1);
		}
		else
			Logger::error("Could not load model: {}", path);

		return p_model;
	}

	void ModelManager::clear()
	{
		model.clear();
		m_modelTimes.clear();
	}
}