#include "Xna/ContentPipeline/App.hpp"
#include "Xna/ContentPipeline/ProcessorManager.hpp"
#include <format>
#include <stdexcept>
#include <string>
#include <Xna/CSharp/Type.hpp>

namespace Xna::Pipeline {
	struct Resources {
		static constexpr std::string_view CantFindProcessor = "Cannot find content processor '{0}'.";
		static constexpr std::string_view CantDeduceProcessorNoneAvailable = "Cannot autodetect which processor to use for '{0}'.There are no importers which handle this file type.Specify the importer that handles this file type in your project.";
	};

	IContentProcessor* ProcessorManager::GetInstance(std::string& processorName, OpaqueDataDictionary const& parameters, ContentIdentity const& contentIdentity, ContentBuildLogger& buildLogger) {
		const auto& registries = App::GetProcessorRegistry().GetRegistries();

		std::optional<std::string> sourceProcessorName;
		bool found = false;

		for (size_t i = 0; i < registries.size(); ++i) {
			sourceProcessorName = App::GetProcessorRegistry().GetName(i);

			if (sourceProcessorName && *sourceProcessorName == processorName) {
				found = true;
				break;
			}

			auto optName = App::GetProcessorRegistry().GetOptionalName(i);
			if (optName && *optName == processorName) {
				found = true;
				break;
			}
		}

		if (!found || !sourceProcessorName)
			throw std::runtime_error(std::format(Resources::CantFindProcessor, processorName));

		auto instance = App::GetProcessorRegistry().CreateInstance(*sourceProcessorName);

		if (!instance)
			throw std::runtime_error(std::format(Resources::CantFindProcessor, processorName));

		SetProcessorParameters(instance, parameters, contentIdentity, buildLogger);

		return instance;
	}

	void ProcessorManager::SetProcessorParameters(
		IContentProcessor* processor,
		OpaqueDataDictionary const& parameters,
		ContentIdentity const& /*contentIdentity*/,
		ContentBuildLogger& /*buildLogger*/) {
		if (processor != nullptr && parameters != nullptr && parameters.Count() > 0) {
			processor->ApplyParameters(parameters);
		}
	}	
}