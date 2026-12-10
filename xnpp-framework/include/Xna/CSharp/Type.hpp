#pragma once

#include <array>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <typeinfo>
#include <vector>
#include <Xna/Macros/Api.hpp>

//////////////////////////////////////////////////////////////////
// TYPE TRAITS & CONTAINER HELPERS                              //
//////////////////////////////////////////////////////////////////
namespace Xna {
	template <typename TENUM>
	constexpr void SetFlag(int& current, TENUM flag) noexcept {
		current |= static_cast<int>(flag);
	}

	template <typename TENUM>
	constexpr void SetFlag(int& current, TENUM flag1, TENUM flag2) noexcept {
		current |= static_cast<int>(flag1) | static_cast<int>(flag2);
	}

	template <typename TENUM>
	constexpr bool HasFlag(int current, TENUM flag) noexcept {
		return (current & static_cast<int>(flag)) == static_cast<int>(flag);
	}	

	template <typename T> struct is_shared_ptr : std::false_type {};
	template <typename T> struct is_shared_ptr<std::shared_ptr<T>> : std::true_type {};

	template <typename T> struct is_weak_ptr : std::false_type {};
	template <typename T> struct is_weak_ptr<std::weak_ptr<T>> : std::true_type {};

	template <typename T> struct is_unique_ptr : std::false_type {};
	template <typename T, typename Deleter> struct is_unique_ptr<std::unique_ptr<T, Deleter>> : std::true_type {};

	template <typename T>
	constexpr bool is_smart_pointer_v =
		is_shared_ptr<T>::value || is_unique_ptr<T>::value || is_weak_ptr<T>::value;

	template <typename T> struct is_std_vector : std::false_type {};
	template <typename T, typename Alloc> struct is_std_vector<std::vector<T, Alloc>> : std::true_type {};

	template <typename T> struct is_std_array : std::false_type {};
	template <typename T, std::size_t N> struct is_std_array<std::array<T, N>> : std::true_type {};

	template <typename T>
	constexpr bool is_array_like_v =
		std::is_array_v<T> || is_std_vector<T>::value || is_std_array<T>::value;

	template <typename T> struct UnwrapSmartPtr { using type = T; };
	template <typename T> struct UnwrapSmartPtr<std::shared_ptr<T>> { using type = T; };
	template <typename T, typename D> struct UnwrapSmartPtr<std::unique_ptr<T, D>> { using type = T; };
	template <typename T> struct UnwrapSmartPtr<std::weak_ptr<T>> { using type = T; };
}

//////////////////////////////////////////////////////////////////
// ELEMENT TYPE						                            //
//////////////////////////////////////////////////////////////////
namespace Xna {
	// Caso base: tipos simples não possuem elemento interno
	template <typename T>
	struct ElementType {
		using type = void;
	};

	// Ponteiros brutos (T*)
	template <typename T>
	struct ElementType<T*> {
		using type = T;
	};

	// Smart pointers
	template <typename T>
	struct ElementType<std::shared_ptr<T>> {
		using type = T;
	};

	template <typename T, typename Deleter>
	struct ElementType<std::unique_ptr<T, Deleter>> {
		using type = T;
	};

	template <typename T>
	struct ElementType<std::weak_ptr<T>> {
		using type = T;
	};

	// Arrays estilo C (T[N] e T[])
	template <typename T, std::size_t N>
	struct ElementType<T[N]> {
		using type = T;
	};

	template <typename T>
	struct ElementType<T[]> {
		using type = T;
	};

	// Containers contíguos (std::vector e std::array)
	template <typename T, typename Alloc>
	struct ElementType<std::vector<T, Alloc>> {
		using type = T;
	};

	template <typename T, std::size_t N>
	struct ElementType<std::array<T, N>> {
		using type = T;
	};

	template <typename T>
	using element_type_t = typename ElementType<std::remove_cvref_t<T>>::type;
}

//////////////////////////////////////////////////////////////////
// TYPE								                            //
//////////////////////////////////////////////////////////////////
namespace Xna {
	enum class TypeFlags : int {
		None = 0,
		Array = 1 << 1, // 2
		Pointer = 1 << 2, // 4
		Class = 1 << 3, // 8
		Enum = 1 << 4, // 16
		Primitive = 1 << 5, // 32
		ValueType = 1 << 6, // 64
		SmartPointer = 1 << 7, // 128
		ReferenceType = 1 << 8, // 256
		Interface = 1 << 9, // 512
	};

	class XNPP_API Type {
	public:
		using ElementTypeFn = Type(*)() noexcept;

		Type() noexcept : info_(&typeid(void)) {}
		Type(const std::type_info& info) noexcept : info_(&info) {}

		// Comparação segura entre limites de DLL
		bool operator==(const Type& other) const noexcept {
			return flags == other.flags && (*info_ == *other.info_);
		}

		//Obtém se contém um tipo interno (de um array ou ponteiro)
		//Tipos simples não possuem tipo interno.
		constexpr bool HasElementType() const noexcept {
			return elementTypeFn_ != nullptr;
		}

		//Obtém o tipo interno.
		Type GetElementType() const noexcept {
			return elementTypeFn_ ? elementTypeFn_() : Empty();
		}

		static Type* GetType(const std::string& typeName);

		constexpr TypeFlags GetFlags() const noexcept {
			return static_cast<TypeFlags>(flags);
		}

		constexpr bool IsValueType() const noexcept { return HasFlag(flags, TypeFlags::ValueType); }
		constexpr bool IsArray() const noexcept { return HasFlag(flags, TypeFlags::Array); }
		constexpr bool IsPointer() const noexcept { return HasFlag(flags, TypeFlags::Pointer); }
		constexpr bool IsEnum() const noexcept { return HasFlag(flags, TypeFlags::Enum); }

		std::string_view Name() const noexcept { return info_->name(); }
		std::size_t HashCode() const noexcept { return info_->hash_code(); }

		template <class T> friend Type Typeof() noexcept;
		template <class T> friend Type Typeof(const T&) noexcept;

		static Type Empty() noexcept { return Type(); }
		static std::map<std::string, Type>& NamedTypes();

	private:
		template <class T> static Type FromTemplate() noexcept;

		const std::type_info* info_;
		ElementTypeFn elementTypeFn_{ nullptr };
		int flags{ 0 };
	};

	template <class T> Type Typeof() noexcept { return Type::FromTemplate<T>(); }
	template <class T> Type Typeof(const T&) noexcept { return Type::FromTemplate<T>(); }

	template <class T> Type Type::FromTemplate() noexcept {
		// Remove const, volatile e referências (&, &&)
		using CleanT = std::remove_cvref_t<T>;
		int flags{ 0 };

		if constexpr (std::is_arithmetic_v<CleanT>) {
			SetFlag(flags, TypeFlags::Primitive, TypeFlags::ValueType);
		}
		else if constexpr (std::is_enum_v<CleanT>) {
			SetFlag(flags, TypeFlags::Enum, TypeFlags::ValueType);
		}
		else if constexpr (std::is_pointer_v<CleanT> || is_smart_pointer_v<CleanT>) {
			SetFlag(flags, TypeFlags::Pointer, TypeFlags::ReferenceType);

			if constexpr (is_smart_pointer_v<CleanT>) {
				SetFlag(flags, TypeFlags::SmartPointer);
			}
		}
		else if constexpr (is_array_like_v<CleanT>) {
			SetFlag(flags, TypeFlags::Array);

			if constexpr (std::is_array_v<CleanT>) {
				SetFlag(flags, TypeFlags::Pointer, TypeFlags::ReferenceType);
			}
			else {
				// std::vector e std::array são structs/classes em C++
				SetFlag(flags, TypeFlags::Class, TypeFlags::ValueType);
			}
		}
		else if constexpr (std::is_class_v<CleanT>) {
			SetFlag(flags, TypeFlags::Class);

			if constexpr (std::is_abstract_v<CleanT>) {
				SetFlag(flags, TypeFlags::Interface, TypeFlags::ReferenceType);
			}
			else {
				SetFlag(flags, TypeFlags::ValueType);
			}
		}

		Type type = typeid(CleanT);
		type.flags = flags;

		using InnerT = element_type_t<CleanT>;
		if constexpr (!std::is_void_v<InnerT>) {
			type.elementTypeFn_ = &Typeof<InnerT>;
		}

		return type;
	}
}

namespace std {
	template <> struct hash<Xna::Type> {
		std::size_t operator()(const Xna::Type& t) const noexcept {
			return t.HashCode();
		}
	};
}