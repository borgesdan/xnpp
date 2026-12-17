#include <Xna/CSharp/Type.hpp>

namespace Xna {
	std::vector<Type>& Type::Cache() {
		static std::vector<Type> cache;
		return cache;
	}

	void Type::SetOptionalName(std::string_view optName) {
		optionalName_ = optName;

		for (auto& cached : Cache()) {
			if (cached == *this) {
				cached.optionalName_ = optName;
				break;
			}
		}
	}

	Type* Type::GetTypeByName(std::string_view typeName) {
		if (typeName.empty())
			return nullptr;

		for (auto& type : Cache()) {
			if (type.Name() == typeName)
				return &type;
		}

		return nullptr;
	}

	Type* Type::GetTypeByOptionalName(std::string_view optName) {
		if (optName.empty())
			return nullptr;

		for (auto& type : Cache()) {
			if (type.OptionalName() == optName)
				return &type;
		}

		return nullptr;
	}

	Type* Type::GetType(std::string_view name) {
		if (auto* byName = GetTypeByName(name))
			return byName;

		return GetTypeByOptionalName(name);
	}
}