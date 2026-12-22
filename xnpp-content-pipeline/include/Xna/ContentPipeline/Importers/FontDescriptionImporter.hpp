#pragma once

#include "../ContentImporter.hpp"
#include "../Graphics/FontDescription.hpp"
#include <Xna/Macros/Api.hpp>

namespace Xna::Pipeline {
	struct FontDescriptionImporter : public ContentImporter<FontDescription> {
		std::optional<ContentImporterAttribute> GetAttribute() const override {
			ContentImporterAttribute attr({ ".spritefont" });
			attr.DisplayName("FontDescription Importer");
			attr.DefaultProcessor("FontDescriptionProcessor");
			attr.CacheImportedData(false);
			return attr;
		}

		XNPP_API FontDescription ImportT(std::filesystem::path const& filename, ContentImporterContext& context) override;
	};
}