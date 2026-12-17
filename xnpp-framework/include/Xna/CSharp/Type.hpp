#pragma once

#include <array>
#include <cstddef>
#include <functional>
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
}

//////////////////////////////////////////////////////////////////
// ELEMENT TYPE                                                 //
//////////////////////////////////////////////////////////////////
namespace Xna {
	template <typename T>
	struct ElementType {
		using type = void;
	};

	template <typename T>
	struct ElementType<T*> {
		using type = T;
	};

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

	template <typename T, std::size_t N>
	struct ElementType<T[N]> {
		using type = T;
	};

	template <typename T>
	struct ElementType<T[]> {
		using type = T;
	};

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

	// Extrai o tipo base caso T seja std::shared_ptr<U> (usado para registrar Typeof<U>())
	template <typename T>
	struct UnwrapSmartPtr {
		using type = T;
	};

	template <typename T>
	struct UnwrapSmartPtr<std::shared_ptr<T>> {
		using type = T;
	};
}

//////////////////////////////////////////////////////////////////
// TYPE                                                         //
//////////////////////////////////////////////////////////////////
namespace Xna {
	enum class TypeFlags : int {
		None = 0,
		Array = 1 << 1,
		Pointer = 1 << 2,
		Class = 1 << 3,
		Enum = 1 << 4,
		Primitive = 1 << 5,
		ValueType = 1 << 6,
		SmartPointer = 1 << 7,
		ReferenceType = 1 << 8,
		Interface = 1 << 9,
	};

	class XNPP_API Type {
	public:
		using ElementTypeFn = Type(*)();

		Type() noexcept : info_(&typeid(void)) {}
		Type(const std::type_info& info) noexcept : info_(&info) {}

		// Compara a identidade do tipo (ignora optionalName_ propositalmente)
		bool operator==(const Type& other) const noexcept {
			return flags == other.flags && (*info_ == *other.info_);
		}

		constexpr bool HasElementType() const noexcept {
			return elementTypeFn_ != nullptr;
		}

		Type GetElementType() const noexcept {
			return elementTypeFn_ ? elementTypeFn_() : Empty();
		}

		constexpr TypeFlags GetFlags() const noexcept {
			return static_cast<TypeFlags>(flags);
		}

		constexpr bool IsValueType() const noexcept { return HasFlag(flags, TypeFlags::ValueType); }
		constexpr bool IsArray() const noexcept { return HasFlag(flags, TypeFlags::Array); }
		constexpr bool IsPointer() const noexcept { return HasFlag(flags, TypeFlags::Pointer); }
		constexpr bool IsEnum() const noexcept { return HasFlag(flags, TypeFlags::Enum); }

		std::string_view Name() const noexcept { return info_->name(); }
		std::string_view OptionalName() const noexcept { return optionalName_; }
		std::size_t HashCode() const noexcept { return info_->hash_code(); }

		// Define o nome opcional na instância atual e sincroniza no Cache
		void SetOptionalName(std::string_view optName);

		// Cache interno e funções de busca
		static std::vector<Type>& Cache();
		static Type* GetTypeByName(std::string_view typeName);
		static Type* GetTypeByOptionalName(std::string_view optName);
		static Type* GetType(std::string_view name);

		template <class T> friend Type Typeof();
		template <class T> friend Type Typeof(const T&);

		static Type Empty() noexcept { return Type(); }

	private:
		template <class T> static Type FromTemplate();

		const std::type_info* info_;
		ElementTypeFn elementTypeFn_{ nullptr };
		int flags{ 0 };
		std::string optionalName_;
	};

	template <class T> Type Typeof() { return Type::FromTemplate<T>(); }
	template <class T> Type Typeof(const T&) { return Type::FromTemplate<T>(); }

	template <class T> Type Type::FromTemplate() {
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

		// Retorna o Type já cacheado (mantendo optionalName_ se existir) ou insere no Cache
		auto& cache = Cache();
		for (const auto& cached : cache) {
			if (cached == type) {
				return cached;
			}
		}

		cache.push_back(type);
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