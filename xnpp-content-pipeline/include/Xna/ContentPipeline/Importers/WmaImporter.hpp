#pragma once

#include "Xna/ContentPipeline/ContentImporter.hpp"
#include "Xna/ContentPipeline/Audio/AudioContent.hpp"
#include <Xna/Macros/Api.hpp>

namespace Xna::Pipeline {
	struct WmaImporter : public ContentImporter<AudioContent> {
		std::optional<ContentImporterAttribute> GetAttribute() const override {
			ContentImporterAttribute attr({ ".wma" });
			attr.DisplayName("Wma Importer");
			attr.DefaultProcessor("SongProcessor");
			attr.CacheImportedData(false);
			return attr;
		}

		XNPP_API AudioContent ImportT(std::filesystem::path const& filename, ContentImporterContext& context) override;
	};
}