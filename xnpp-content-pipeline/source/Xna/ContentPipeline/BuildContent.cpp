#include "Xna/ContentPipeline/BuildContent.hpp"
#include "Xna/ContentPipeline/CompileItem.hpp"
#include "Xna/ContentPipeline/BuildRequestProxy.hpp"

#include <nlohmann/json.hpp>
#include <fstream>
#include <unordered_set>

namespace Xna {
	namespace {
		struct CachedBuildEntry {
			int64_t sourceTimestamp{ 0 };
			std::string outputFile;
			std::string importer;
			std::string processor;
			std::unordered_map<std::string, int64_t> dependencies;
		};

		struct IncrementalCacheData {
			int32_t targetPlatform{ 0 };
			int32_t targetProfile{ 0 };
			bool compressContent{ false };
			std::string buildConfiguration;
			std::unordered_map<std::string, CachedBuildEntry> items;
		};

		std::string NormalizeKey(const std::filesystem::path& path) {
			return path.lexically_normal().generic_string();
		}

		int64_t GetFileTimestampTicks(const std::filesystem::path& path) {
			std::error_code ec;
			auto ftime = std::filesystem::last_write_time(path, ec);
			if (ec)
				return -1;
			return ftime.time_since_epoch().count();
		}

		std::filesystem::path ComputeExpectedOutputPath(const BuildCoordinatorSettings& settings, const CompileItem& item) {
			auto assetName = item.Name.empty() ? item.Include : std::filesystem::path(item.Name);
			assetName.replace_extension();
			auto outPath = settings.OutputDirectory / assetName;
			outPath += ".xnb";
			return outPath.lexically_normal();
		}

		IncrementalCacheData LoadIncrementalCache(const std::filesystem::path& cachePath) {
			IncrementalCacheData cache;
			if (!std::filesystem::exists(cachePath))
				return cache;

			std::ifstream file(cachePath);
			if (!file.is_open())
				return cache;

			nlohmann::json j;
			try {
				file >> j;
			}
			catch (const nlohmann::json::parse_error&) {
				return cache;
			}

			cache.targetPlatform = j.value("targetPlatform", -1);
			cache.targetProfile = j.value("targetProfile", -1);
			cache.compressContent = j.value("compressContent", false);
			cache.buildConfiguration = j.value("buildConfiguration", "");

			if (j.contains("items") && j["items"].is_object()) {
				for (const auto& [key, val] : j["items"].items()) {
					CachedBuildEntry entry;
					entry.sourceTimestamp = val.value("sourceTimestamp", int64_t{ -1 });
					entry.outputFile = val.value("outputFile", "");
					entry.importer = val.value("importer", "");
					entry.processor = val.value("processor", "");

					if (val.contains("dependencies") && val["dependencies"].is_object()) {
						for (const auto& [depKey, depVal] : val["dependencies"].items()) {
							if (depVal.is_number_integer()) {
								entry.dependencies[depKey] = depVal.get<int64_t>();
							}
						}
					}

					cache.items[key] = std::move(entry);
				}
			}

			return cache;
		}

		void SaveIncrementalCache(const std::filesystem::path& cachePath, const IncrementalCacheData& cache) {
			nlohmann::json j;
			j["targetPlatform"] = cache.targetPlatform;
			j["targetProfile"] = cache.targetProfile;
			j["compressContent"] = cache.compressContent;
			j["buildConfiguration"] = cache.buildConfiguration;

			nlohmann::json jItems = nlohmann::json::object();
			for (const auto& [key, entry] : cache.items) {
				nlohmann::json jDeps = nlohmann::json::object();
				for (const auto& [depPath, depTs] : entry.dependencies) {
					jDeps[depPath] = depTs;
				}

				jItems[key] = {
					{ "sourceTimestamp", entry.sourceTimestamp },
					{ "outputFile", entry.outputFile },
					{ "importer", entry.importer },
					{ "processor", entry.processor },
					{ "dependencies", std::move(jDeps) }
				};
			}

			j["items"] = std::move(jItems);

			std::error_code ec;
			std::filesystem::create_directories(cachePath.parent_path(), ec);

			std::ofstream file(cachePath);
			if (file.is_open()) {
				file << j.dump(2);
			}
		}

		bool NeedsRebuild(
			const std::filesystem::path& sourcePath,
			const std::filesystem::path& expectedOutput,
			const std::string& importer,
			const std::string& processor,
			const CachedBuildEntry* cached) {

			if (!cached)
				return true;
			if (cached->importer != importer || cached->processor != processor)
				return true;
			if (cached->outputFile.empty() || !std::filesystem::exists(cached->outputFile))
				return true;
			if (NormalizeKey(cached->outputFile) != NormalizeKey(expectedOutput))
				return true;

			const int64_t currentTs = GetFileTimestampTicks(sourcePath);
			if (currentTs < 0 || currentTs != cached->sourceTimestamp)
				return true;

			for (const auto& [depPath, depTs] : cached->dependencies) {
				if (GetFileTimestampTicks(depPath) != depTs)
					return true;
			}

			return false;
		}
	}

	void BuildContent::CopyItems(BuildCoordinatorSettings settings) {
		for (const auto& i : copyAssets) {
			auto file = i.Include;

			auto filename = file;
			filename.replace_extension();
			const auto extension = file.extension();

			if (!i.Name.empty() && filename != i.Name) {
				file.replace_filename(i.Name);
				file.replace_extension(extension);
			}

			auto source = settings.GetAbsolutePath(i.Include);
			auto destination = settings.OutputDirectory / file;

			logger.LogImportantMessage("Copying file: {0} to {1}", i.Include.string(), destination.string());

			try {
				const auto options = i.CopyOptions();
				auto directory = destination.parent_path();
				if (!std::filesystem::exists(directory))
					std::filesystem::create_directories(directory);

				if (options == CopyToOutputDirectoryOptions::Always) {
					std::filesystem::copy_file(source, destination, std::filesystem::copy_options::overwrite_existing);
				}
				else if (options == CopyToOutputDirectoryOptions::PreserveNewest) {
					auto result = std::filesystem::copy_file(source, destination, std::filesystem::copy_options::update_existing);
					if (!result)
						logger.LogMessage("The file was preserved.");
				}
			}
			catch (std::exception const& ex) {
				logger.LogImportantMessage("Failed copy file: {0}. Ex: {1}", filename.string(), ex.what());
			}
		}
	}

	BuildContent::BuildContent(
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
		std::vector<NoneItem> const& copyAssets)
		: logger(std::move(logger)),
		targetPlatform(targetPlatform),
		targetProfile(targetProfile),
		buildConfiguration(buildConfiguration),
		compressContent(compressContent),
		rootDirectory(rootDirectory),
		loggerRootDirectory(loggerRootDirectory),
		intermediateDirectory(intermediateDirectory),
		outputDirectory(outputDirectory),
		rebuildAll(rebuildAll),
		sourceAssets(sourceAssets),
		copyAssets(copyAssets) {}

	bool BuildContent::Execute() {
		std::vector<std::filesystem::path> outputContent;
		std::vector<std::filesystem::path> rebuiltContent;
		std::vector<std::filesystem::path> intermediates;
		std::unordered_map<std::filesystem::path, TimePoint> dependencyTimestamps;
		std::vector<std::pair<std::filesystem::path, std::string>> warnings;

		TimestampCache timestampCache;

		BuildCoordinatorSettings settings;
		settings.TargetPlatform = targetPlatform;
		settings.TargetProfile = targetProfile;
		settings.BuildConfiguration = buildConfiguration;
		settings.CompressContent = compressContent;
		settings.RootDirectory = rootDirectory;
		settings.LoggerRootDirectory = loggerRootDirectory;
		settings.IntermediateDirectory = intermediateDirectory;
		settings.OutputDirectory = outputDirectory;
		settings.RebuildAll = rebuildAll;
		settings.InitializePaths();

		const auto cachePath = settings.IncrementalCacheFilename();
		IncrementalCacheData cache;

		if (!rebuildAll) {
			cache = LoadIncrementalCache(cachePath);
			const bool settingsMatch =
				cache.targetPlatform == static_cast<int32_t>(settings.TargetPlatform) &&
				cache.targetProfile == static_cast<int32_t>(settings.TargetProfile) &&
				cache.compressContent == settings.CompressContent &&
				cache.buildConfiguration == settings.BuildConfiguration;

			if (!settingsMatch) {
				cache.items.clear();
			}
		}

		cache.targetPlatform = static_cast<int32_t>(settings.TargetPlatform);
		cache.targetProfile = static_cast<int32_t>(settings.TargetProfile);
		cache.compressContent = settings.CompressContent;
		cache.buildConfiguration = settings.BuildConfiguration;

		std::vector<CompileItem> itemsToBuild;
		std::unordered_set<std::string> activeKeys;

		for (const auto& item : sourceAssets) {
			const std::string key = NormalizeKey(item.Include);
			activeKeys.insert(key);

			const auto sourcePath = settings.GetAbsolutePath(item.Include);
			const auto expectedOutput = ComputeExpectedOutputPath(settings, item);

			std::string importer = item.Importer;
			std::string processor = item.Processor;
			BuildRequestProxy::FixRequest(item, importer, processor);

			const CachedBuildEntry* cachedEntry = nullptr;
			if (auto it = cache.items.find(key); it != cache.items.end()) {
				cachedEntry = &it->second;
			}

			if (rebuildAll || NeedsRebuild(sourcePath, expectedOutput, importer, processor, cachedEntry)) {
				itemsToBuild.push_back(item);
			}
		}

		// Remove arquivos .xnb órfãos de itens que saíram do content.json
		bool cacheDirty = false;
		for (auto it = cache.items.begin(); it != cache.items.end(); ) {
			if (!activeKeys.contains(it->first)) {
				if (!it->second.outputFile.empty()) {
					std::error_code ec;
					std::filesystem::remove(it->second.outputFile, ec);
				}
				it = cache.items.erase(it);
				cacheDirty = true;
			}
			else {
				++it;
			}
		}

		bool value = true;

		if (itemsToBuild.empty()) {
			logger.LogImportantMessage("All {0} content items are up to date. Skipping rebuild.", sourceAssets.size());
		}
		else {
			logger.LogImportantMessage("Rebuilding {0} of {1} content items...", itemsToBuild.size(), sourceAssets.size());

			value = RunTheBuild(
				settings,
				timestampCache,
				itemsToBuild,
				outputContent,
				rebuiltContent,
				intermediates,
				dependencyTimestamps,
				warnings);

			if (value) {
				std::unordered_map<std::string, int64_t> globalDeps;
				for (const auto& [depPath, _] : dependencyTimestamps) {
					const int64_t ts = GetFileTimestampTicks(depPath);
					if (ts >= 0) {
						globalDeps[NormalizeKey(depPath)] = ts;
					}
				}

				for (const auto& item : itemsToBuild) {
					const std::string key = NormalizeKey(item.Include);
					const auto sourcePath = settings.GetAbsolutePath(item.Include);
					const auto expectedOutput = ComputeExpectedOutputPath(settings, item);

					std::string importer = item.Importer;
					std::string processor = item.Processor;
					BuildRequestProxy::FixRequest(item, importer, processor);

					CachedBuildEntry entry;
					entry.sourceTimestamp = GetFileTimestampTicks(sourcePath);
					entry.outputFile = NormalizeKey(expectedOutput);
					entry.importer = importer;
					entry.processor = processor;
					entry.dependencies = globalDeps;

					cache.items[key] = std::move(entry);
				}

				cacheDirty = true;
			}
		}

		if (cacheDirty) {
			SaveIncrementalCache(cachePath, cache);
		}

		if (value)
			CopyItems(settings);

		return value;
	}

	void BuildContent::RequestBuild(BuildCoordinator& coordinator, CompileItem const& item) {
		auto include = item.Include;
		auto assetName = item.Name.empty() ? item.Include : std::filesystem::path(item.Name);
		assetName.replace_extension();

		if (!include.is_absolute())
			include = rootDirectory / include;

		std::string importer = item.Importer;
		std::string processor = item.Processor;
		BuildRequestProxy::FixRequest(item, importer, processor);

		coordinator.RequestBuild(include, assetName, importer, processor, nullptr);
	}

	bool BuildContent::RunTheBuild(BuildCoordinatorSettings& settings,
		TimestampCache timestampCache,
		std::vector<CompileItem> const& sourceAssets,
		std::vector<std::filesystem::path>& outputContent,
		std::vector<std::filesystem::path>& rebuiltContent,
		std::vector<std::filesystem::path>& intermediates,
		std::unordered_map<std::filesystem::path, TimePoint>& dependencyTimestamps,
		std::vector<std::pair<std::filesystem::path, std::string>>& warnings) {

		auto coordinator = BuildCoordinator(logger, settings, timestampCache);

		for (const auto& sourceAsset : sourceAssets)
			RequestBuild(coordinator, sourceAsset);

		coordinator.RunTheBuild();
		outputContent = coordinator.GetOutputFiles();
		rebuiltContent = coordinator.GetRebuiltFiles();
		intermediates = coordinator.GetIntermediateFiles();
		dependencyTimestamps = coordinator.GetDependencyTimestamps();
		warnings = coordinator.GetWarnings();

		return true;
	}
}