#pragma once

#include "BuildCoordinatorSettings.hpp"
#include "Shared.hpp"
#include "TimestampCache.hpp"
#include "ContentBuildLogger.hpp"
#include "BuildCoordinator.hpp"
#include "CompileItem.hpp"
#include <filesystem>
#include <unordered_map>
#include <vector>
#include <string>

namespace Xna::Pipeline {
	struct BuildContent {
		XNPP_API BuildContent(
			ContentBuildLogger logger,
			TargetPlatform targetPlatform,
			GraphicsProfile targetProfile,
			std::string const& buildConfiguration,
			bool compressContent,
			std::filesystem::path const& rootDirectory,
			std::filesystem::path const& loggerRootDirectory,
			std::filesystem::path const& intermediateDirectory,
			std::filesystem::path const& outputDirectory,
			bool rebuildAll,
			std::vector<CompileItem> const& sourceAssets,
			std::vector<NoneItem> const& copyAssets
		);

		XNPP_API bool Execute();

	private:
		XNPP_API bool RunTheBuild(BuildCoordinatorSettings& settings,
			TimestampCache timestampCache,
			std::vector<CompileItem> const& sourceAssets,
			std::vector<std::filesystem::path>& outputContent,
			std::vector<std::filesystem::path>& rebuiltContent,
			std::vector<std::filesystem::path>& intermediates,
			std::unordered_map<std::filesystem::path, TimePoint>& dependencyTimestamps,
			std::vector<std::pair<std::filesystem::path, std::string>>& warnings);

		XNPP_API void RequestBuild(BuildCoordinator& coordinator, CompileItem const& item);
		XNPP_API void CopyItems(BuildCoordinatorSettings settings);

	private:
		ContentBuildLogger logger{ nullptr };
		TargetPlatform targetPlatform{ TargetPlatform::CrossDesktop };
		GraphicsProfile targetProfile{ GraphicsProfile::HiDef };
		std::string buildConfiguration{};
		bool compressContent{ false };
		std::filesystem::path rootDirectory{};
		std::filesystem::path loggerRootDirectory{};
		std::filesystem::path intermediateDirectory{};
		std::filesystem::path outputDirectory{};
		bool rebuildAll{ false };
		std::vector<CompileItem> sourceAssets{};
		std::vector<NoneItem> copyAssets{};
	};
}