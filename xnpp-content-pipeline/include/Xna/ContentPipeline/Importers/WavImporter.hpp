#pragma once

#include "Xna/ContentPipeline/ContentImporter.hpp"
#include "Xna/ContentPipeline/Audio/AudioContent.hpp"
#include <Xna/Macros/Api.hpp>

namespace Xna::Pipeline {
	struct WavImporter : public ContentImporter<AudioContent> {
		std::optional<ContentImporterAttribute> GetAttribute() const override {
			ContentImporterAttribute attr({ ".wav" });
			attr.DisplayName("Wav Importer");			
			attr.DefaultProcessor("SoundEffectProcessor");
			attr.CacheImportedData(false);
			return attr;
		}

		XNPP_API AudioContent ImportT(std::filesystem::path const& filename, ContentImporterContext& context) override;
	};
}