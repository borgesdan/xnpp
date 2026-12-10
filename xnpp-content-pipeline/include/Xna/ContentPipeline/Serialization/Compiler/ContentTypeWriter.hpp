#ifndef XNA_COMPILER_CONTENTTYPEWRITER_HPP
#define XNA_COMPILER_CONTENTTYPEWRITER_HPP

#include <string>
#include <cstdint>
#include <any>
#include <vector>
#include "Xna/ContentPipeline/TargetPlatform.hpp"
#include <Xna/CSharp/Type.hpp>
#include <stdexcept>
#include "_ContentWriter.hpp"
#include "_ContentCompiler.hpp"
#include <Xna/Internal/TypeRegistry.hpp>

namespace Xna {
	struct ContentTypeWriter {
		virtual ~ContentTypeWriter() = default;

		virtual std::string GetRuntimeReader(TargetPlatform targetPlatform) = 0;
		virtual int32_t TypeVersion() const { return 0; }
		
		//TODO: [!] avaliar
		virtual inline bool TargetIsValueType() const { return targetType.IsValueType(); };

		inline Type TargetType() const { return targetType; }

		inline virtual bool ShouldCompressContent(TargetPlatform targetPlatform, std::any const& value) {
			return true;
		}

	protected:
		inline ContentTypeWriter(Type const& targetType) : targetType(targetType){}

		inline ContentTypeWriter(
			Type const& targetType,
			bool isGenericType,
			std::vector<Type> genericTypes)
			: targetType(targetType), isGenericType(isGenericType), genericArgumentWriters(genericTypes) {
		}

		virtual void Initialize(ContentCompiler& compiler) {

		}

		virtual void Write(ContentWriter& output, std::any const& value) = 0;		

	private:
		void DoInitialize(ContentCompiler& compiler);
	private:
		Type targetType;
		bool isGenericType{ false };
		std::vector<Type> genericArgumentWriters;

		friend class ContentWriter;
		friend class ContentCompiler;
	};

	template <typename T>
	struct ContentTypeWriterT : public ContentTypeWriter {
		~ContentTypeWriterT() override = default;

	protected:
		ContentTypeWriterT()
			: ContentTypeWriter(Typeof<T>()) {
		}		
		
		virtual void WriteT(ContentWriter& output, const T* value) = 0;

		void Write(ContentWriter& output, std::any const& value){
			const auto value1 = CastType(value);
			WriteT(output, &value1);
		}

	private:
		static T CastType(std::any const& value) {
			if (!value.has_value())
				throw std::runtime_error("value");

			try {
				const auto value1 = std::any_cast<T>(value);
				return value1;
			}
			catch (std::exception& ex) {
				throw std::runtime_error("value");
			}
		}

		friend class ContentWriter;
	};
}

#endif