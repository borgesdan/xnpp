#pragma once

#include <any>
#include <cstddef>
#include <functional>
#include <queue>
#include <stdexcept>
#include <unordered_map>
#include <Xna/CSharp/IO.hpp>
#include "_ContentWriter.hpp"
#include "_ContentCompiler.hpp"
#include "ContentTypeWriter.hpp"
#include "Xna/ContentPipeline/ExternalReference.hpp"
#include "Xna/ContentPipeline/PathUtils.hpp"

namespace Xna::Pipeline {
	struct ContentWriter::Implementation {
		ContentCompiler compiler{ nullptr };
		std::shared_ptr<Stream> finalOutput;
		std::shared_ptr<MemoryStream> headerData{ nullptr };
		std::shared_ptr<MemoryStream> contentData{ nullptr };
		std::vector<std::shared_ptr<ContentTypeWriter>> typeWriters;
		Xna::Pipeline::TargetPlatform targetPlatform{ TargetPlatform::Windows };
		GraphicsProfile targetProfile{ GraphicsProfile::HiDef };
		bool compressContent{ false };
		std::filesystem::path rootDirectory;
		std::filesystem::path referenceRelocationPath;

		std::unordered_map<const void*, int32_t> sharedResourceNames;
		std::unordered_map<Type, int32_t> typeTable;
		std::unordered_map<const void*, bool> recurseDetector;
		std::queue<std::function<void(ContentWriter&)>> sharedResources;
	};

	template <typename T>
	void ContentWriter::WriteExternalReference(const ExternalReference<T>* reference) {
		if (reference == nullptr || reference->Filename().empty()) {
			BinaryWriter::Write(std::string_view(""));
			return;
		}

		auto filename1 = reference->Filename();
		if (!filename1.has_extension() || filename1.extension() != ".xnb") {
			throw std::runtime_error("filename must end with .xnb");
		}

		filename1.replace_extension();

		std::error_code ec;
		auto relativePath = std::filesystem::relative(filename1, impl->rootDirectory, ec);

		if (ec || relativePath.empty()) {
			relativePath = filename1.filename();
		}

		std::string outPath = relativePath.lexically_normal().generic_string();

		// Remove prefixo "bin/<Platform>/" caso impl->rootDirectory aponte para a raiz de Content/
		// (Garanta que o ideal seja passar OutputDirectory como base ou usar impl->referenceRelocationPath no ContentReader)
		BinaryWriter::Write(std::string_view(outPath));
	}

	template <typename T> void ContentWriter::WriteSharedResource(const T* value) {
		if (value == nullptr) {
			Write7BitEncodedInt(0);
		}
		else {
			size_t num{ 0 };
			const bool contains = impl->sharedResourceNames.contains(value);

			if (!contains) {
				num = impl->sharedResourceNames.size() + 1;
				impl->sharedResourceNames[value] = static_cast<int32_t>(num);
				impl->sharedResources.push([value](ContentWriter& writer) {
					writer.WriteObject(value);
					});
			}
			else {
				num = impl->sharedResourceNames[value];
			}

			Write7BitEncodedInt(static_cast<int32_t>(num));
		}
	}

	template <typename T> void ContentWriter::InvokeWriter(const T* value, ContentTypeWriter& writer) {
		auto contentTypeWriter = dynamic_cast<ContentTypeWriterT<T>*>(&writer);

		if (contentTypeWriter != nullptr)
			contentTypeWriter->WriteT(*this, value);
		else {
			writer.Write(*this, *value);
		}
	}

	template <typename T> void ContentWriter::InvokeWriter(std::any const& value, ContentTypeWriter& writer) {
		auto contentTypeWriter = dynamic_cast<ContentTypeWriterT<T>*>(&writer);

		if (contentTypeWriter != nullptr) {
			auto value1 = std::any_cast<T>(value);
			contentTypeWriter->WriteT(*this, &value1);
		}
		else
			writer.Write(*this, value);
	}

	template <typename T> void ContentWriter::WriteRawObject(const T* value, ContentTypeWriter& typeWriter) {
		if (value == nullptr)
			throw std::runtime_error("value");

		InvokeWriter(value, typeWriter);
	}

	template <typename T> void ContentWriter::WriteRawObject(const T* value) {
		if (value == nullptr)
			throw std::runtime_error("value");

		int32_t _{ 0 };
		auto typeWriter = GetTypeWriter(Typeof<T>(), _);
		InvokeWriter(value, *typeWriter);
	}

	template <typename T> void ContentWriter::WriteObject(const T* value, ContentTypeWriter& typeWriter) {
		if (typeWriter.TargetIsValueType())
			InvokeWriter(value, typeWriter);
		else
			WriteObject(value);
	}

	template <typename T> void ContentWriter::WriteObject(const T* value) {
		if (value == nullptr) {
			Write7BitEncodedInt(0);
			return;
		}

		int32_t typeIndex{ 0 };
		std::shared_ptr<ContentTypeWriter> typeWriter;

		if constexpr (std::same_as<std::remove_cvref_t<T>, std::any>) {
			auto type = Type(value->type());
			typeWriter = GetTypeWriter(type, typeIndex);
		}
		else {
			typeWriter = GetTypeWriter(Typeof<T>(), typeIndex);
		}

		if (!typeWriter)
			throw std::runtime_error("TypeWriter not found.");

		Write7BitEncodedInt(typeIndex + 1);

		if (impl->recurseDetector.contains(value))
			throw std::runtime_error("Circular reference detected during serialization.");

		impl->recurseDetector[value] = true;
		InvokeWriter(value, *typeWriter);
		impl->recurseDetector.erase(value);
	}

	inline Xna::Pipeline::TargetPlatform ContentWriter::TargetPlatform() const {
		return impl->targetPlatform;
	}
}
