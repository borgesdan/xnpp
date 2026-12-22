#pragma once

#include <cstdint>
#include <string>
#include <Xna/Macros/Api.hpp>
#include "Xna/ContentPipeline/Graphics/ModelContent.hpp"
#include "Xna/ContentPipeline/Serialization/Compiler/BuiltinTypeWriter.hpp"
#include "Xna/ContentPipeline/Serialization/Compiler/ContentWriter.hpp"

namespace Xna::Pipeline {
	struct StringWriter final : public BuiltinTypeWriter<std::string> {
		std::string GetRuntimeReader(TargetPlatform /*targetPlatform*/) override {
			return "StringReader";
		}
	protected:
		void WriteT(ContentWriter& output, const std::string* value) override {
			BinaryWriter& bin = output;
			bin.Write(std::string_view(*value));
		}
	};

	struct VertexDeclarationWriter final : public BuiltinTypeWriter<VertexDeclarationContent> {
		std::string GetRuntimeReader(TargetPlatform /*targetPlatform*/) override {
			return "VertexDeclarationReader";
		}
	protected:
		void WriteT(ContentWriter& output, const VertexDeclarationContent* value) override {
			BinaryWriter& bin = output;
			bin.Write(value->VertexStride);
			bin.Write(static_cast<uint32_t>(value->VertexElements.size()));

			for (const auto& el : value->VertexElements) {
				bin.Write(static_cast<int32_t>(el.Offset));
				bin.Write(static_cast<int32_t>(el.VertexElementFormat));
				bin.Write(static_cast<int32_t>(el.VertexElementUsage));
				bin.Write(static_cast<int32_t>(el.UsageIndex));
			}
		}
	};

	struct VertexBufferWriter final : public BuiltinTypeWriter<VertexBufferContent> {
		std::string GetRuntimeReader(TargetPlatform /*targetPlatform*/) override {
			return "VertexBufferReader";
		}
	protected:
		void WriteT(ContentWriter& output, const VertexBufferContent* value) override {
			output.WriteRawObject(&value->VertexDeclaration);

			BinaryWriter& bin = output;
			bin.Write(value->VertexCount);
			bin.Write(std::span<const uint8_t>{ value->VertexData });
		}
	};

	struct IndexBufferWriter final : public BuiltinTypeWriter<IndexBufferContent> {
		std::string GetRuntimeReader(TargetPlatform /*targetPlatform*/) override {
			return "IndexBufferReader";
		}
	protected:
		void WriteT(ContentWriter& output, const IndexBufferContent* value) override {
			BinaryWriter& bin = output;
			bin.Write(value->Is16Bit);
			bin.Write(static_cast<uint32_t>(value->IndexData.size()));
			bin.Write(std::span<const uint8_t>{ value->IndexData });
		}
	};

	struct BasicMaterialWriter final : public BuiltinTypeWriter<BasicMaterialContent> {
		std::string GetRuntimeReader(TargetPlatform /*targetPlatform*/) override {
			return "BasicEffectReader";
		}
	protected:
		void WriteT(ContentWriter& output, const BasicMaterialContent* value) override {
			const auto texRef = value->Texture();
			output.WriteExternalReference(&texRef);

			output.Write(value->DiffuseColor.value_or(Vector3::One()));
			output.Write(value->EmissiveColor.value_or(Vector3::Zero()));
			output.Write(value->SpecularColor.value_or(Vector3::Zero()));

			BinaryWriter& bin = output;
			bin.Write(value->SpecularPower.value_or(16.0f));
			bin.Write(value->Alpha.value_or(1.0f));
			bin.Write(value->VertexColorEnabled.value_or(false));
		}
	};

	struct XNPP_API ModelWriter final : public BuiltinTypeWriter<ModelContent> {
		std::string GetRuntimeReader(TargetPlatform /*targetPlatform*/) override {
			return "ModelReader";
		}
	protected:
		void WriteT(ContentWriter& output, const ModelContent* value) override;
	};
}