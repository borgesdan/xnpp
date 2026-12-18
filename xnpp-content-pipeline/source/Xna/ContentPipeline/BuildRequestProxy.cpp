#include <Xna/ContentPipeline/BuildRequestProxy.hpp>
#include <stdexcept>
#include <span>
#include <format>

namespace Xna {
	static constexpr std::array<std::string_view, 28> kFileExtensions = {
		//0-21 texturas 2D
		".bmp", ".dds", ".dib", ".hdr", ".jpg", ".jpeg",
		".pfm", ".png", ".ppm", ".tga", ".gif",
		".BMP", ".DDS", ".DIB", ".HDR", ".JPG", ".JPEG",
		".PFM", ".PNG", ".PPM", ".TGA", ".GIF",
		//22-23 Efeitos de som
		".wav", ".WAV",
		//24-25 Sons
		".ogg", ".OGG",
		//26-27 Fontes
		".spritefont", ".SPRITEFONT"
	};

	static bool FixTexture2D(CompileItem const& item, std::string& importer, std::string& processor) {
		auto extension = item.Include.extension();
		auto span = std::span{ kFileExtensions }.first(22);

		for (const auto& ext : span) {
			if (extension == ext) {
				importer = "Texture2DImporter";
				processor = "Texture2DProcessor";
				return true;
			}
		}

		return false;
	}

	static bool FixSoundEffect(CompileItem const& item, std::string& importer, std::string& processor) {
		auto extension = item.Include.extension();
		auto span = std::span{ kFileExtensions }.subspan(22, 2);

		for (const auto& ext : span) {
			if (extension == ext) {
				importer = "WavImporter";
				processor = "SoundEffectProcessor";
				return true;
			}
		}

		return false;
	}

	static bool FixSongs(CompileItem const& item, std::string& importer, std::string& processor) {
		auto extension = item.Include.extension();
		auto span = std::span{ kFileExtensions }.subspan(23, 2);

		for (const auto& ext : span) {
			if (extension == ext) {
				importer = "OggImporter";
				processor = "SongProcessor";
				return true;
			}
		}

		return false;
	}

	static bool FixFonts(CompileItem const& item, std::string& importer, std::string& processor) {
		auto extension = item.Include.extension();
		auto span = std::span{ kFileExtensions }.subspan(25, 2);

		for (const auto& ext : span) {
			if (extension == ext) {
				importer = "FontDescriptionImporter";
				processor = "FontDescriptionProcessor";
				return true;
			}
		}

		return false;
	}

	void BuildRequestProxy::FixRequest(CompileItem const& item, std::string& importer, std::string& processor) {
		if (importer.empty()) {
			//Busca um importer/processor válido
			if (FixTexture2D(item, importer, processor)) return;
			if (FixSoundEffect(item, importer, processor)) return;
			if (FixSongs(item, importer, processor)) return;
			if (FixFonts(item, importer, processor)) return;

			auto file = item.Include.string();
			throw std::runtime_error(std::format("Extensão de arquivo não suportada: {0}, em", file));
		}

		if (importer == "TextureImporter") {
			if (FixTexture2D(item, importer, processor))
				return;

			auto file = item.Include.string();
			throw std::runtime_error(std::format("Extensão de arquivo não suportada: {0}, em", file));
		}
	}
}