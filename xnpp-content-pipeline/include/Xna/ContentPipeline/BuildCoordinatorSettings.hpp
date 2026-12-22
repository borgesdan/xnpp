#pragma once

#include <filesystem>
#include <string>
#include "Xna/ContentPipeline/TargetPlatform.hpp"
#include <Xna/Framework/Graphics/Graphics.hpp>
#include <Xna/Macros/Api.hpp>

namespace Xna::Pipeline {
    struct BuildCoordinatorSettings final {
    public:
        static inline const std::string CacheFilenameWithoutDirectory = "ContentPipeline.xml";
        static inline const std::string IncrementalCacheFilenameWithoutDirectory = "content-cache.json";

        Xna::Pipeline::TargetPlatform TargetPlatform;
        GraphicsProfile TargetProfile;
        std::string BuildConfiguration;
        bool CompressContent{ false };
        std::filesystem::path RootDirectory;
        std::filesystem::path LoggerRootDirectory;
        std::filesystem::path IntermediateDirectory;
        std::filesystem::path OutputDirectory;
        bool RebuildAll{ false };

        XNPP_API void InitializePaths();

        std::filesystem::path CacheFilename() const {
            return IntermediateDirectory / CacheFilenameWithoutDirectory;
        }

        std::filesystem::path IncrementalCacheFilename() const {
            return IntermediateDirectory / IncrementalCacheFilenameWithoutDirectory;
        }

        XNPP_API std::filesystem::path GetAbsolutePath(std::filesystem::path const& path) const;
        XNPP_API std::filesystem::path GetRelativePath(std::filesystem::path const& path) const;

        inline bool MatchesPreviousSettings(BuildCoordinatorSettings const other) const {
            return TargetPlatform == other.TargetPlatform
                && TargetProfile == other.TargetProfile
                && CompressContent == other.CompressContent
                && BuildConfiguration == other.BuildConfiguration
                && RootDirectory == other.RootDirectory
                && IntermediateDirectory == other.IntermediateDirectory
                && OutputDirectory == other.OutputDirectory;
        }

        constexpr bool operator==(const BuildCoordinatorSettings& other) const noexcept {
            return TargetPlatform == other.TargetPlatform
                && TargetProfile == other.TargetProfile
                && BuildConfiguration == other.BuildConfiguration
                && CompressContent == other.CompressContent
                && RootDirectory == other.RootDirectory
                && LoggerRootDirectory == other.LoggerRootDirectory
                && IntermediateDirectory == other.IntermediateDirectory
                && OutputDirectory == other.OutputDirectory
                && RebuildAll == other.RebuildAll;
        }

    private:
        XNPP_API std::filesystem::path PrepareOutputDirectory(std::filesystem::path directory, std::filesystem::path defaultValue);

        static inline const std::filesystem::path defaultIntermediateDirectory = "obj";
        static inline const std::filesystem::path defaultOutputDirectory = "bin";
    };
}