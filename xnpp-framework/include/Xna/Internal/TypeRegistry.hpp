#pragma once

#include <Xna/CSharp/Type.hpp>
#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
#include <type_traits>
#include <vector>

namespace Xna {
	template <typename TBASE>
	class TypeRegistry {
	public:
		template <typename T>
		void Add(T const& value, std::string_view optName = "") {
			static_assert(std::is_base_of_v<TBASE, T>, "T deve herdar de TBASE.");

			Type type = Typeof<T>();

			if (!optName.empty()) {
				type.SetOptionalName(optName);
			}

			// Se o tipo já foi registrado, atualiza o nome opcional caso necessário e retorna
			for (auto& existing : values) {
				if (existing.type == type) {
					if (!optName.empty()) {
						existing.type.SetOptionalName(optName);
					}
					return;
				}
			}

			auto pBase = std::static_pointer_cast<TBASE>(std::make_shared<T>(value));

			InternalType internal;
			internal.value = std::move(pBase);
			internal.type = std::move(type);

			values.push_back(std::move(internal));
			needUpdate = true;
		}

		TBASE* CreateInstance(Type const& type) const {
			for (const auto& item : values) {
				if (item.type == type)
					return item.value.get();
			}

			return nullptr;
		}

		TBASE* CreateInstance(std::string_view name) const {
			if (name.empty())
				return nullptr;

			for (const auto& item : values) {
				if (item.type.Name() == name || item.type.OptionalName() == name)
					return item.value.get();
			}

			return nullptr;
		}

		std::optional<std::string_view> GetName(size_t index) const {
			if (index >= values.size())
				return std::nullopt;

			return values[index].type.Name();
		}

		std::optional<std::string_view> GetOptionalName(size_t index) const {
			if (index >= values.size())
				return std::nullopt;

			return values[index].type.OptionalName();
		}

		const std::vector<std::shared_ptr<TBASE>>& GetRegistries() {
			UpdateObjs();
			return objs;
		}

	private:
		struct InternalType {
			Type type;
			std::shared_ptr<TBASE> value;
		};

		std::vector<InternalType> values;
		std::vector<std::shared_ptr<TBASE>> objs;
		bool needUpdate = false;

		void UpdateObjs() {
			if (needUpdate) {
				objs.clear();
				objs.reserve(values.size());
				for (const auto& item : values) {
					objs.push_back(item.value);
				}
				needUpdate = false;
			}
		}
	};
}