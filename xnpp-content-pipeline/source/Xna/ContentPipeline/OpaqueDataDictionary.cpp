#include "Xna/ContentPipeline/OpaqueDataDictionary.hpp"
#include <stdexcept>

namespace Xna::Pipeline {
	using Base = NamedValueDictionary<std::any>;

	std::string OpaqueDataDictionary::GetContentAsXml() const {
		throw std::runtime_error("OpaqueDataDictionary::GetContentAsXml is not implemented.");
	}

	void OpaqueDataDictionary::AddItem(std::string const& key, std::any const& value) {
		impl->contentAsXml = std::nullopt;
		Base::AddItem(key, value);
	}

	void OpaqueDataDictionary::ClearItems() {
		impl->contentAsXml = std::nullopt;
		Base::ClearItems();
	}

	bool OpaqueDataDictionary::RemoveItem(std::string const& key) {
		impl->contentAsXml = std::nullopt;
		return Base::RemoveItem(key);
	}

	void OpaqueDataDictionary::SetItem(std::string const& key, std::any const& value) {
		impl->contentAsXml = std::nullopt;
		Base::SetItem(key, value);
	}
}