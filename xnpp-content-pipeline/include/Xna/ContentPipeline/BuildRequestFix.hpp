#pragma once

#include "BuildRequest.hpp"

namespace Xna {
	struct BuildRequestFix {
		static inline const std::vector<std::filesystem::path> TEXTURE2D_EXTENSIONS = {
			".bmp", ".dds", ".dib", ".hdr", ".jpg", ".jpeg", ".pfm", ".png", ".ppm", ".tga", ".gif"
		};

		static void FixRequest(CompileItem const& item, std::string& importer, std::string& processor) {
			if (importer == "TextureImporter") {
				if (FixTexture2D(item, importer, processor))
					return;
			}	
		}

	private:
		inline static bool FixTexture2D(CompileItem const& item, std::string& importer, std::string& processor) {
			auto extension = item.Include.extension();
			bool ok{ false };
			for (const auto& ex : TEXTURE2D_EXTENSIONS) {
				if (extension == ex) {
					ok = true;
					break;
				}
			}

			if (!ok)
				return false;

			importer = "Texture2DImporter";
			processor = "Texture2DProcessor";
			return true;
		}
	};
}