#pragma once

#include <iostream>
#include <typeinfo>
#include <vector>
#include <memory>
#include <map>
#include <string>
#include <optional>
#include <functional>
#include <cstddef>
#include <Xna/Macros/Api.hpp>

namespace Xna {
	template <typename TENUM>
	static constexpr void SetFlag(int& current, TENUM flag) {
		current |= static_cast<int>(flag);
	}

	template <typename TENUM>
	static constexpr void SetFlag(int& current, TENUM flag1, TENUM flag2) {
		current |= static_cast<int>(flag1) | static_cast<int>(flag2);
	}

	template <typename TENUM>
	static constexpr bool HasFlag(int const& current, TENUM flag) {
		return (current & static_cast<int>(flag)) == static_cast<int>(flag);
	}

	//////////////////////////////////////////////////////////////////
	// TYPE TRAITS & SMART POINTER HELPERS                          //
	//////////////////////////////////////////////////////////////////

	template <typename T> struct is_shared_ptr : std::false_type {};
	template <typename T> struct is_shared_ptr<std::shared_ptr<T>> : std::true_type {};
	template <typename T> struct is_weak_ptr : std::false_type {};
	template <typename T> struct is_weak_ptr<std::weak_ptr<T>> : std::true_type {};
	template <typename T> struct is_unique_ptr : std::false_type {};
	template <typename T> struct is_unique_ptr<std::unique_ptr<T>> : std::true_type {};

	template <typename T>
	static constexpr bool IsSmartPointer() noexcept {
		return is_shared_ptr<T>::value || is_unique_ptr<T>::value || is_weak_ptr<T>::value;
	}

	// Extrai o tipo base caso T seja std::shared_ptr<U> (usado para registrar Typeof<U>())
	template <typename T>
	struct UnwrapSmartPtr {
		using type = T;
	};

	template <typename T>
	struct UnwrapSmartPtr<std::shared_ptr<T>> {
		using type = T;
	};

	enum class TypeFlags {
		None = 1 << 0,
		Array = 1 << 1,//2
		Pointer = 1 << 2, //4
		Class = 1 << 3, //8
		Enum = 1 << 4, //16
		Primitive = 1 << 5, //32
		ValueType = 1 << 6, //64
		SmartPointer = 1 << 7, //128
		ReferenceType = 1 << 8, //256
		Interface = 1 << 9, //512
	};

	class XNPP_API Type {
	public:
		inline bool operator==(const Type& other) const {
			return *info_ == *other.info_;
		}

		static Type* GetType(std::string const& typeName);

		inline bool IsValueType() const { return HasFlag(flags, TypeFlags::ValueType); }

		inline const std::type_info& info() const { return *info_; }
		inline std::string Name() const { return info_->name(); }
		inline bool operator<(const Type& other) const { return info_->name() < other.info().name(); }

		template <class T> friend Type Typeof();
		template <class T> friend Type Typeof(T const& _);

		static Type Empty() { return Type(); }

		Type() : info_(&typeid(void)) {}
		Type(const std::type_info& info) : info_(&info) {}

	private:
		template <class T> static Type FromTemplate();

	private:
		const std::type_info* info_;
		int flags{ 0 };

	public:
		static std::map<std::string, Type>& NamedTypes();
	};

	template <class T> Type Typeof() { return Type::FromTemplate<T>(); }
	template <class T> Type Typeof(T const& _) { return Type::FromTemplate<T>(); }

	template <class T> Type Type::FromTemplate() {
		int flags{ 0 };

		if constexpr (std::is_arithmetic<T>::value) {
			SetFlag(flags, TypeFlags::Primitive, TypeFlags::ValueType);
		}
		else if constexpr (std::is_class<T>::value) {
			SetFlag(flags, TypeFlags::Class);			

			if constexpr (std::is_abstract<T>::value) {
				SetFlag(flags, TypeFlags::Interface);
				SetFlag(flags, TypeFlags::ReferenceType);
			}
			else {
				SetFlag(flags, TypeFlags::ValueType);
			}
		}
		else if constexpr (std::is_enum<T>::value) {
			SetFlag(flags, TypeFlags::Enum, TypeFlags::ValueType);
		}
		else if constexpr (std::is_pointer<T>::value || IsSmartPointer<T>()) {
			SetFlag(flags, TypeFlags::Pointer);
			SetFlag(flags, TypeFlags::ReferenceType);

			if constexpr (IsSmartPointer<T>())
				SetFlag(flags, TypeFlags::SmartPointer);
		}
		else if constexpr (std::is_array<T>::value) {
			SetFlag(flags, TypeFlags::Pointer);
			SetFlag(flags, TypeFlags::Array);
			SetFlag(flags, TypeFlags::ReferenceType);
		}

		Type type = typeid(T);
		type.flags = flags;
		return type;
	}
}

namespace std {
	template <> struct hash<Xna::Type> {
		size_t operator()(const Xna::Type& t) const noexcept {
			return std::hash<std::string>{}(std::string(t.info().name()));
		}
	};
}

