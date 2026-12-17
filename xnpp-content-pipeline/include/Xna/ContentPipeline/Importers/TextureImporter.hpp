#pragma once

#include "Xna/ContentPipeline/ContentImporter.hpp"
#include "../Graphics/TextureContent.hpp"
#include "../Graphics/Texture2DContent.hpp"
#include <memory>
#include <Xna/Macros/Api.hpp>

namespace Xna {
	struct Texture2DImporter : public ContentImporter<Texture2DContent> {
		std::optional<ContentImporterAttribute> GetAttribute() const override {
			ContentImporterAttribute attr({ ".bmp", ".dds", ".dib", ".hdr", ".jpg", ".jpeg", ".pfm", ".png", ".ppm", ".tga", ".gif" });
			attr.DisplayName("Texture Importer - XNPP");
			attr.DefaultProcessor("Texture2DProcessor");
			attr.CacheImportedData(false);
			return attr;
		}

		XNPP_API Texture2DContent ImportT(std::filesystem::path const& file, ContentImporterContext& context) override;
	};
}
