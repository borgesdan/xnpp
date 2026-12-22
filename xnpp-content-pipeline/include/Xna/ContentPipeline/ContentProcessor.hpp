#pragma once

#include <any>
#include <stdexcept>
#include <Xna/CSharp/Type.hpp>
#include <Xna/Internal/TypeRegistry.hpp>
#include "ContentProcessorContext.hpp"
#include "OpaqueDataDictionary.hpp"

namespace Xna::Pipeline {
	struct IContentProcessor {
		virtual ~IContentProcessor() = default;
		virtual std::any Process(std::any& input, ContentProcessorContext& context) = 0;
		virtual Type InputType() const = 0;
		virtual Type OutputType() const = 0;
		virtual void ApplyParameters(OpaqueDataDictionary const& /*parameters*/) {}
	};

	template <typename TInput, typename TOutput>
	struct ContentProcessor : public IContentProcessor {
		~ContentProcessor() override = default;

		virtual TOutput ProcessT(TInput& input, ContentProcessorContext& context) = 0;

		std::any Process(std::any& input, ContentProcessorContext& context) override {
			if (!input.has_value())
				throw std::runtime_error("input");

			try {
				auto input1 = std::any_cast<TInput>(input);
				return ProcessT(input1, context);
			}
			catch (std::exception const& ex) {
				throw std::runtime_error(ex.what());
			}
		}

		Type InputType() const override { 
			return Typeof<TInput>(); 
		}

		Type OutputType() const override { 
			return Typeof<TOutput>();
		}
	};
}
