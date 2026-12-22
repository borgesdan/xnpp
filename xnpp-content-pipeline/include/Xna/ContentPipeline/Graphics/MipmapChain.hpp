#pragma once

#include "BitmapContent.hpp"
#include <vector>
#include <cstddef>
#include <memory>

//---------------------------------------------------//
//MIPMAP CHAIN
//---------------------------------------------------//
namespace Xna::Pipeline {
	class MipmapChain {
	public:
		MipmapChain() = default;

		MipmapChain(std::shared_ptr<BitmapContent> const& bitmap) {
			m_items.push_back(bitmap);
		}

		typename std::vector<std::shared_ptr<BitmapContent>>::iterator begin() { return m_items.begin(); }
		typename std::vector<std::shared_ptr<BitmapContent>>::iterator end() { return m_items.end(); }
		typename std::vector<std::shared_ptr<BitmapContent>>::const_iterator begin() const { return m_items.begin(); }
		typename std::vector<std::shared_ptr<BitmapContent>>::const_iterator end() const { return m_items.end(); }

		std::vector<std::shared_ptr<BitmapContent>>& Items() { return m_items; }
		std::shared_ptr<BitmapContent>& operator[](size_t index) { return m_items[index]; }

		size_t Count() const noexcept { return m_items.size(); }

	private:
		std::vector<std::shared_ptr<BitmapContent>> m_items;
	};
}

//---------------------------------------------------//
//MIPMAP CHAIN COLLECTION
//---------------------------------------------------//
namespace Xna::Pipeline {
	class MipmapChainCollection {
	public:
		MipmapChainCollection() {}

		MipmapChainCollection(size_t initialSize, bool fixedSize) : fixedSize(fixedSize) {
			for (size_t index = 0; index < initialSize; ++index)
				m_items.push_back(MipmapChain());
		}

		typename std::vector<MipmapChain>::iterator begin() { return m_items.begin(); }
		typename std::vector<MipmapChain>::iterator end() { return m_items.end(); }
		typename std::vector<MipmapChain>::const_iterator begin() const { return m_items.begin(); }
		typename std::vector<MipmapChain>::const_iterator end() const { return m_items.end(); }

		std::vector<MipmapChain>& Items() {	return m_items;	}

		MipmapChain& operator[](size_t index) { return m_items[index]; }

		size_t Count() const noexcept { return m_items.size(); }

	private:
		bool fixedSize{ false };
		std::vector<MipmapChain> m_items;
	};
}
