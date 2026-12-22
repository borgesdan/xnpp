#include "Xna/ContentPipeline/BuildCoordinatorSettings.hpp"
#include "Xna/ContentPipeline/PathUtils.hpp"
#include <stdexcept>

namespace Xna::Pipeline {
	void BuildCoordinatorSettings::InitializePaths() {
		if (RootDirectory.empty())
			throw std::runtime_error("Root directory is empty.");

		RootDirectory = PathUtils::GetFullDirectoryName(RootDirectory);
		IntermediateDirectory = PrepareOutputDirectory(IntermediateDirectory, "obj");
		OutputDirectory = PrepareOutputDirectory(OutputDirectory, "bin");
	}

	static std::string ToString(TargetPlatform platform) {
		switch (platform) {
		case TargetPlatform::Windows:
			return "Windows";
		case TargetPlatform::Linux:
			return "Linux";
		case TargetPlatform::Mac:
			return "Mac";
		case TargetPlatform::CrossDesktop:
			return "CrossDesktop";
		default:
			throw std::runtime_error("Platform not supported.");
		}
	}

	std::filesystem::path BuildCoordinatorSettings::PrepareOutputDirectory(std::filesystem::path directory, std::filesystem::path defaultValue) {
		if (directory.empty()) {
			directory = RootDirectory / defaultValue / ToString(TargetPlatform);

			if (!BuildConfiguration.empty())
				directory /= BuildConfiguration;
		}
		else {
			directory = PathUtils::GetFullDirectoryName(directory);
		}

		PathUtils::CreateDirectory(directory);
		return directory;
	}

	std::filesystem::path BuildCoordinatorSettings::GetAbsolutePath(std::filesystem::path const& path) const {
		if (path.empty())
			throw std::invalid_argument("Path is empty.");

		if (path.is_absolute())
			return path.lexically_normal();

		return (RootDirectory / path).lexically_normal();
	}

	std::filesystem::path BuildCoordinatorSettings::GetRelativePath(std::filesystem::path const& path) const {
		if (!path.is_absolute())
			return path.lexically_normal();

		std::error_code ec;
		auto rel = std::filesystem::relative(path, RootDirectory, ec);
		if (!ec && !rel.empty() && rel.native().find(L"..") != 0)
			return rel;

		return path.lexically_normal();
	}
}