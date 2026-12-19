#pragma once

#include "Xna/ContentPipeline/ContentItem.hpp"
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <unordered_map>
#include <vector>
#include <Xna/Macros/Api.hpp>
#include <Xna/Macros/Utils.hpp>

//---------------------------------------------------//
//CHARACTER REGION
//---------------------------------------------------//
namespace Xna {
	struct CharacterRegion {
		uint32_t Start{ 0 };
		uint32_t End{ 0 };

		constexpr CharacterRegion() = default;
		constexpr CharacterRegion(uint32_t start, uint32_t end) : Start(start), End(end) {}
	};
}

//---------------------------------------------------//
//CHARACTER COLLECTION
//---------------------------------------------------//
namespace Xna {
	class CharacterCollection {
	public:
		CharacterCollection() {
			charsAdded = std::unordered_map<uint32_t, bool>();
		}

		void Add(uint32_t item) {
			charsAdded[item] = true;
		}

		void Clear() {
			charsAdded.clear();
		}

		bool Contains(uint32_t item) const {
			return charsAdded.contains(item);
		}

		size_t Count() const {
			return charsAdded.size();
		}

		constexpr bool IsReadOnly() const { return false; }

		bool Remove(uint32_t item) {
			if (!charsAdded.contains(item))
				return false;

			charsAdded.erase(item);
			return true;
		}

		std::vector<uint32_t> CharList() const {
			std::vector<uint32_t> charList;
			for (auto const& [character, exists] : charsAdded) {
				charList.push_back(character);
			}

			return charList;
		}


		std::unordered_map<uint32_t, bool>::iterator begin() { return charsAdded.begin(); }
		std::unordered_map<uint32_t, bool>::iterator end() { return charsAdded.end(); }
		std::unordered_map<uint32_t, bool>::const_iterator begin() const { return charsAdded.cbegin(); }
		std::unordered_map<uint32_t, bool>::const_iterator end() const { return charsAdded.cend(); }

	private:
		std::unordered_map<uint32_t, bool> charsAdded;
	};
}

//---------------------------------------------------//
//FONT DESCRIPTION
//---------------------------------------------------//
namespace Xna {
	enum class FontDescriptionStyle
	{
		Regular = 0,
		Bold = 1,
		Italic = 2,
	};

	struct XNPP_API FontDescription : public ContentItem {
		std::filesystem::path FontName;
		float Size{ 0 };
		float Spacing{ 0 };
		bool UseKerning{ false };
		FontDescriptionStyle Style{ FontDescriptionStyle::Regular };
		std::optional<uint32_t> DefaultCharacter;
		CharacterCollection Characters{};

		std::vector<CharacterRegion> CharacterRegions() const;
		void CharacterRegions(std::vector<CharacterRegion> const& value);
	};
}
