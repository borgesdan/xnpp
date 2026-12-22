#pragma once

#include <optional>
#include <filesystem>
#include "ContentBuildLogger.hpp"
#include "BuildContent.hpp"
#include <Xna/Macros/Api.hpp>

namespace Xna::Pipeline {
	struct BuildTask {
		XNPP_API static bool OpenProject(std::filesystem::path const& filename);

	private:		
		static inline ContentBuildLogger logger = nullptr;
	};
}

