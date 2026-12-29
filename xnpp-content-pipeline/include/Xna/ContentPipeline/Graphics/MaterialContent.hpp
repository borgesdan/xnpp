#pragma once

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <Xna/Framework/Framework.hpp>
#include <Xna/Macros/Api.hpp>
#include "Xna/ContentPipeline/ContentItem.hpp"
#include "Xna/ContentPipeline/ExternalReference.hpp"
#include "Xna/ContentPipeline/Graphics/TextureContent.hpp"

namespace Xna::Pipeline {
	using TextureReferenceDictionary = std::map<std::string, ExternalReference<TextureContent>>;

	struct XNPP_API MaterialContent : public ContentItem {
		~MaterialContent() override = default;

		TextureReferenceDictionary Textures;
	};

	struct XNPP_API BasicMaterialContent final : public MaterialContent {
		static constexpr const char* TextureKey = "Texture";

		std::optional<Vector3> DiffuseColor{ Vector3::One() };
		std::optional<Vector3> EmissiveColor{ Vector3::Zero() };
		std::optional<Vector3> SpecularColor{ Vector3::Zero() };
		std::optional<float> SpecularPower{ 16.0f };
		std::optional<float> Alpha{ 1.0f };
		std::optional<bool> VertexColorEnabled{ false };

		[[nodiscard]] ExternalReference<TextureContent> Texture() const {
			if (auto it = Textures.find(TextureKey); it != Textures.end()) {
				return it->second;
			}
			return {};
		}

		void Texture(ExternalReference<TextureContent> const& value) {
			if (value.Filename().empty()) {
				Textures.erase(TextureKey);
			}
			else {
				Textures[TextureKey] = value;
			}
		}
	};

	struct XNPP_API EffectMaterialContent final : public MaterialContent {
		std::string EffectName;

		// Helper opcional para manter compatibilidade com o padrão XNA (Textures["Texture"])
		[[nodiscard]] ExternalReference<TextureContent> Texture() const {
			if (auto it = Textures.find("Texture"); it != Textures.end()) {
				return it->second;
			}
			return {};
		}

		void Texture(ExternalReference<TextureContent> const& value) {
			if (value.Filename().empty()) {
				Textures.erase("Texture");
			}
			else {
				Textures["Texture"] = value;
			}
		}
	};

	struct XNPP_API SkinnedMaterialContent final : public MaterialContent {
		static constexpr const char* TextureKey = "Texture";

		std::optional<Vector3> DiffuseColor{ Vector3::One() };
		std::optional<Vector3> EmissiveColor{ Vector3::Zero() };
		std::optional<Vector3> SpecularColor{ Vector3::Zero() };
		std::optional<float> SpecularPower{ 16.0f };
		std::optional<float> Alpha{ 1.0f };
		int32_t WeightsPerVertex{ 4 };

		[[nodiscard]] ExternalReference<TextureContent> Texture() const {
			if (auto it = Textures.find(TextureKey); it != Textures.end()) {
				return it->second;
			}
			return {};
		}

		void Texture(ExternalReference<TextureContent> const& value) {
			if (value.Filename().empty()) {
				Textures.erase(TextureKey);
			}
			else {
				Textures[TextureKey] = value;
			}
		}
	};
}