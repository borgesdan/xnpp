#ifndef XNA_INTERNAL_TYPEREGISTRY_HPP
#define XNA_INTERNAL_TYPEREGISTRY_HPP

#include <Xna/CSharp/Type.hpp>
#include <memory>
#include <optional>
#include <vector>
#include <cstddef>

namespace Xna {
	template <typename TBASE>
	class TypeRegistry {
	public:
		template <typename T> void Add(T const& value) {
			const auto type = Typeof<T>();

			if (Contains(type))
				return;

			auto pReader = std::make_shared<T>(value);
			auto pBase = dynamic_pointer_cast<TBASE>(pReader);

			auto internal = InternalType();
			internal.value = pBase;
			internal.type = type;

			values.push_back(internal);

			std::string typeName = type.Name().data();
			auto find = Type::NamedTypes().find(typeName);

			if (find == Type::NamedTypes().end())
				Type::NamedTypes().emplace(typeName, Typeof<T>());

			needUpdate = true;
		}

		template <typename T> void Add(T const& value, std::vector<std::string> const& friendlyNames) {
			const auto type = Typeof<T>();
			
			if (Contains(type))
				return;

			auto pReader = std::make_shared<T>(value);
			auto pBase = dynamic_pointer_cast<TBASE>(pReader);

			auto internal = InternalType();
			internal.value = pBase;
			internal.type = type;
			internal.friendlyNames = friendlyNames;

			values.push_back(internal);

			std::string typeName = type.Name().data();
			auto find = Type::NamedTypes().find(typeName);

			if (find == Type::NamedTypes().end())
				Type::NamedTypes().emplace(typeName, Typeof<T>());

			for (const auto& friendlyName : friendlyNames) {
				if (Type::NamedTypes().find(friendlyName) == Type::NamedTypes().end())
					Type::NamedTypes().emplace(friendlyName, Typeof<T>());
			}

			needUpdate = true;
		}

		template <typename T> bool AddFriendlyName(T const& value, std::string const& friendlyName) {
			InternalType internalType;
			
			if (!Contains(typeid(T), internalType))
				return false;

			internalType.friendlyName.push_back(friendlyName);

			return true;
		}

		TBASE* CreateInstance(Type const& type) {
			for (auto& value : values) {
				if (value.type == type)
					return value.value.get();
			}

			return nullptr;
		}

		TBASE* CreateInstance(std::string const& name) {
			for (const auto& value : values) {
				if (value.type.Name() == name)
					return value.value.get();
			}

			for (const auto& value : values) {
				for (const auto& friendly : value.friendlyNames) {
					if (friendly == name)
						return value.value.get();
				}
			}

			return nullptr;
		}

		std::optional<std::string> GetName(size_t index) {
			if (index >= values.size())
				return {};

			std::string str = values[index].type.Name().data();

			return str;
		}

		const std::vector<std::string>& GetFriendlyNames(size_t index) {
			if (index >= values.size()) {
				static const std::vector<std::string> empty;
				return empty;
			}				

			return values[index].friendlyNames;
		}

		const std::vector<std::shared_ptr<TBASE>>& GetRegistries() {
			UpdateObjs();
			return objs;
		}

	private:
		struct InternalType {
			Type type;
			std::vector<std::string> friendlyNames;
			std::shared_ptr<TBASE> value;
		};

		std::vector<InternalType> values;
		std::vector<std::shared_ptr<TBASE>> objs;
		bool needUpdate = false;

		void UpdateObjs() {
			if (needUpdate) {
				objs.reserve(values.size());
				for (auto& value : values) {
					objs.push_back(value.value);
				}
			}
		}

		bool Contains(Type const& type) {
			for (const auto& v : values) {
				if (v.type == type) {
					return true;
				}
			}

			return false;
		}

		bool Contains(Type const& type, InternalType& internalType) {
			for (const auto& v : values) {
				if (v.type == type) {
					internalType = v;
					return true;
				}
			}

			return false;
		}
	};
}

#endif