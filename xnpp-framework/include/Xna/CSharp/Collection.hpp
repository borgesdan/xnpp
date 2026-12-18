#pragma once

#include <vector>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <stdexcept>

namespace Xna {
	// Trait auxiliar: passa por valor (T) se for ponteiro ou tipo primitivo/trivial pequeno;
	// caso contrário, passa por referência constante (const T&).
	template <typename T>
	using CollectionParam = std::conditional_t<
		std::is_pointer_v<T> || (std::is_trivially_copyable_v<T> && sizeof(T) <= sizeof(void*)),
		T,
		const T&
	>;


	// Provides the base class for a generic collection.
	template <class T> class Collection {
	public:
		using ParamType = CollectionParam<T>;

		Collection() = default;
		Collection(std::vector<T> vec) : m_items(std::move(vec)) {}
		Collection(size_t count) : m_items(count) {}

		// Comparação explícita apenas dos itens; não tenta comparar as bases
		// virtuais (IList/ICollection/IEnumerable), que não são comparáveis.
		bool operator==(const Collection<T>& other) const {
			return m_items == other.m_items;
		}

		bool operator!=(const Collection<T>& other) const {
			return !(*this == other);
		}

		virtual ~Collection() = default;

		constexpr size_t Count() const noexcept { return m_items.size(); }

		T& operator[](size_t index) {
			// Lança std::out_of_range em vez de fazer wrap-around silencioso.
			return m_items.at(index);
		}

		bool IsReadOnly() const { return false; }

		void Add(ParamType item) { InsertItem(m_items.size(), item); }

		void Clear() { ClearItems(); }

		void CopyTo(std::vector<T>& array, size_t arrayIndex) const {
			if (arrayIndex + m_items.size() > array.size()) {
				array.resize(arrayIndex + m_items.size());
			}
			std::copy(m_items.begin(), m_items.end(), array.begin() + static_cast<std::ptrdiff_t>(arrayIndex));
		}

		bool Contains(ParamType item) const {
			return std::find(m_items.begin(), m_items.end(), item) != m_items.end();
		}

		typename std::vector<T>::iterator begin() { return m_items.begin(); }
		typename std::vector<T>::iterator end() { return m_items.end(); }
		typename std::vector<T>::const_iterator begin() const { return m_items.begin(); }
		typename std::vector<T>::const_iterator end() const { return m_items.end(); }

		int32_t IndexOf(ParamType item) const {
			const auto it = std::find(m_items.begin(), m_items.end(), item);

			if (it != m_items.end())
				return static_cast<int32_t>(std::distance(m_items.begin(), it));

			return static_cast<int32_t>(-1);
		}

		void Insert(size_t index, ParamType item) {
			InsertItem(index, item);
		}

		bool Remove(ParamType item) {
			const auto num = IndexOf(item);

			if (num < 0)
				return false;

			RemoveItem(static_cast<size_t>(num));
			return true;
		}

		void RemoveAt(size_t index) {
			if (index >= m_items.size())
				return;

			RemoveItem(index);
		}

		const std::vector<T>& Items() const { return m_items; }
		std::vector<T>& Items() { return m_items; }

	protected:
		virtual void ClearItems() { m_items.clear(); }
		virtual void InsertItem(size_t index, ParamType item) { m_items.insert(m_items.begin() + static_cast<std::ptrdiff_t>(index), item); }
		virtual void RemoveItem(size_t index) { m_items.erase(m_items.begin() + static_cast<std::ptrdiff_t>(index)); }
		virtual void SetItem(size_t index, ParamType item) { m_items.at(index) = item; }

		std::vector<T> m_items;
	};
}