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

	template <class T> class IEnumerable {
	public:
		virtual ~IEnumerable() = default;
		virtual typename std::vector<T>::iterator begin() = 0;
		virtual typename std::vector<T>::iterator end() = 0;
		virtual typename std::vector<T>::const_iterator begin() const = 0;
		virtual typename std::vector<T>::const_iterator end() const = 0;
	};

	template <class T> class ICollection : public virtual IEnumerable<T> {
	public:
		using ParamType = CollectionParam<T>;

		virtual ~ICollection() = default;
		virtual size_t Count() const = 0;
		virtual bool IsReadOnly() const = 0;
		virtual void Add(ParamType item) = 0;
		virtual void Clear() = 0;
		virtual bool Contains(ParamType item) const = 0;
		virtual void CopyTo(std::vector<T>& array, size_t arrayIndex) const = 0;
		virtual bool Remove(ParamType item) = 0;
	};

	template <class T> class IList : public virtual ICollection<T> {
	public:
		using ParamType = CollectionParam<T>;

		virtual ~IList() = default;
		virtual T& operator[](size_t index) = 0;
		virtual int32_t IndexOf(ParamType item) const = 0;
		virtual void Insert(size_t index, ParamType item) = 0;
		virtual void RemoveAt(size_t index) = 0;
	};

	// Provides the base class for a generic collection.
	template <class T> class Collection : public IList<T> {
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

		virtual ~Collection() override = default;

		constexpr size_t Count() const noexcept override { return m_items.size(); }

		T& operator[](size_t index) override {
			// Lança std::out_of_range em vez de fazer wrap-around silencioso.
			return m_items.at(index);
		}

		bool IsReadOnly() const override { return false; }

		void Add(ParamType item) override { InsertItem(m_items.size(), item); }

		void Clear() override { ClearItems(); }

		void CopyTo(std::vector<T>& array, size_t arrayIndex) const override {
			if (arrayIndex + m_items.size() > array.size()) {
				array.resize(arrayIndex + m_items.size());
			}
			std::copy(m_items.begin(), m_items.end(), array.begin() + static_cast<std::ptrdiff_t>(arrayIndex));
		}

		bool Contains(ParamType item) const override {
			return std::find(m_items.begin(), m_items.end(), item) != m_items.end();
		}

		typename std::vector<T>::iterator begin() override { return m_items.begin(); }
		typename std::vector<T>::iterator end() override { return m_items.end(); }
		typename std::vector<T>::const_iterator begin() const override { return m_items.begin(); }
		typename std::vector<T>::const_iterator end() const override { return m_items.end(); }

		int32_t IndexOf(ParamType item) const override {
			const auto it = std::find(m_items.begin(), m_items.end(), item);

			if (it != m_items.end())
				return static_cast<int32_t>(std::distance(m_items.begin(), it));

			return static_cast<int32_t>(-1);
		}

		void Insert(size_t index, ParamType item) override {
			InsertItem(index, item);
		}

		bool Remove(ParamType item) override {
			const auto num = IndexOf(item);

			if (num < 0)
				return false;

			RemoveItem(static_cast<size_t>(num));
			return true;
		}

		void RemoveAt(size_t index) override {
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