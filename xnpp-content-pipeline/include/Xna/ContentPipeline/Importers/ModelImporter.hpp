#pragma once

#include <memory>
#include <Xna/Macros/Api.hpp>
#include "Xna/ContentPipeline/ContentImporter.hpp"
#include "Xna/ContentPipeline/Graphics/NodeContent.hpp"

namespace Xna::Pipeline {
	struct XNPP_API ModelImporter final : public ContentImporter<std::shared_ptr<NodeContent>> {
		std::optional<ContentImporterAttribute> GetAttribute() const override {
			ContentImporterAttribute attr({ ".fbx", ".gltf", ".glb", ".obj", ".dae", ".x", ".3ds", ".blend" });
			attr.DisplayName("Model Importer (Assimp) - XNPP");
			attr.DefaultProcessor("ModelProcessor");
			attr.CacheImportedData(false);
			return attr;
		}

		std::shared_ptr<NodeContent> ImportT(std::filesystem::path const& filename, ContentImporterContext& context) override;
	};
}