#include "Xna/ContentPipeline/Serialization/Compiler/ContentWriter.hpp"
#include <stdexcept>

namespace Xna::Pipeline {
	ContentWriter::ContentWriter(
		ContentCompiler compiler,
		std::shared_ptr<Stream> output,
		Xna::Pipeline::TargetPlatform targetPlatform,
		GraphicsProfile targetProfile,
		bool compressContent,
		std::filesystem::path rootDirectory,
		std::filesystem::path referenceRelocationPath) : BinaryWriter() {

		impl = std::make_shared<Implementation>();
		impl->compiler = compiler;
		impl->finalOutput = output;
		impl->targetPlatform = targetPlatform;
		impl->targetProfile = targetProfile;
		impl->compressContent = compressContent;
		impl->rootDirectory = rootDirectory;
		impl->referenceRelocationPath = referenceRelocationPath;
		impl->headerData = std::make_shared<MemoryStream>();
		impl->contentData = std::make_shared<MemoryStream>();
		OutStream(impl->contentData.get());
	}

	std::shared_ptr<ContentTypeWriter> ContentWriter::GetTypeWriter(Type const& type, int32_t& typeIndex) {
		if (impl->typeTable.contains(type)) {
			typeIndex = impl->typeTable[type];
			return impl->typeWriters[static_cast<size_t>(typeIndex)];
		}

		std::vector<Type> dependencies;
		const auto typeWriter = impl->compiler.GetTypeWriter(type, dependencies);

		if (typeWriter == nullptr)
			return nullptr;

		typeIndex = static_cast<int32_t>(impl->typeWriters.size());
		impl->typeWriters.push_back(typeWriter);
		impl->typeTable[type] = typeIndex;

		return typeWriter;
	}

	void ContentWriter::WriteSharedResources() {
		while (!impl->sharedResources.empty()) {
			auto writeFn = std::move(impl->sharedResources.front());
			impl->sharedResources.pop();
			writeFn(*this);
		}
	}

	void ContentWriter::FlushOutput() {
		WriteSharedResources();
		WriteHeader();
		WriteFinalOutput();
	}

	void ContentWriter::WriteHeader() {
		OutStream(impl->headerData.get());
		Write7BitEncodedInt(static_cast<int32_t>(impl->typeWriters.size()));

		for (auto& typeWriter : impl->typeWriters) {
			BinaryWriter::Write(std::string_view(typeWriter->GetRuntimeReader(impl->targetPlatform)));
			BinaryWriter::Write(typeWriter->TypeVersion());
		}

		Write7BitEncodedInt(static_cast<int32_t>(impl->sharedResourceNames.size()));
	}

	void ContentWriter::WriteFinalOutput() {
		OutStream(impl->finalOutput.get());
		BinaryWriter::Write(static_cast<uint8_t>('X'));
		BinaryWriter::Write(static_cast<uint8_t>('N'));
		BinaryWriter::Write(static_cast<uint8_t>('B'));

		if (impl->targetPlatform == TargetPlatform::Windows)
			BinaryWriter::Write(static_cast<uint8_t>('w'));
		else
			BinaryWriter::Write(static_cast<uint8_t>('m'));

		if (impl->compressContent)
			WriteCompressedOutput();
		else
			WriteUncompressedOutput();
	}

	void ContentWriter::WriteUncompressedOutput() {
		WriteVersionNumber(XnbVersion);
		const auto length1 = static_cast<int32_t>(impl->headerData->Length());
		const auto length2 = static_cast<int32_t>(impl->contentData->Length());
		BinaryWriter::Write(XnbPrologueSize + length1 + length2);

		const auto& headerDataBuffer = impl->headerData->GetBuffer();
		const auto& contentDataBuffer = impl->contentData->GetBuffer();

		OutStream()->Write(std::span{ headerDataBuffer }.subspan(0, length1));
		OutStream()->Write(std::span{ contentDataBuffer }.subspan(0, length2));
	}

	void ContentWriter::WriteCompressedOutput() {
		throw std::runtime_error("ContentWriter::WriteCompressedOutput is not implemented.");
	}

	void ContentWriter::WriteVersionNumber(uint16_t version) {
		version |= static_cast<uint16_t>((static_cast<int32_t>(impl->targetProfile) << XnbVersionProfileShift) & XnbVersionProfileMask);
		BinaryWriter::Write(version);
	}

	void ContentWriter::Write(Vector2 const& value) {
		BinaryWriter::Write(value.X);
		BinaryWriter::Write(value.Y);
	}

	void ContentWriter::Write(Vector3 const& value) {
		BinaryWriter::Write(value.X);
		BinaryWriter::Write(value.Y);
		BinaryWriter::Write(value.Z);
	}

	void ContentWriter::Write(Vector4 const& value) {
		BinaryWriter::Write(value.X);
		BinaryWriter::Write(value.Y);
		BinaryWriter::Write(value.Z);
		BinaryWriter::Write(value.W);
	}

	void ContentWriter::Write(Matrix const& value) {
		BinaryWriter::Write(value.M11); BinaryWriter::Write(value.M12); BinaryWriter::Write(value.M13); BinaryWriter::Write(value.M14);
		BinaryWriter::Write(value.M21); BinaryWriter::Write(value.M22); BinaryWriter::Write(value.M23); BinaryWriter::Write(value.M24);
		BinaryWriter::Write(value.M31); BinaryWriter::Write(value.M32); BinaryWriter::Write(value.M33); BinaryWriter::Write(value.M34);
		BinaryWriter::Write(value.M41); BinaryWriter::Write(value.M42); BinaryWriter::Write(value.M43); BinaryWriter::Write(value.M44);
	}

	void ContentWriter::Write(Quaternion const& value) {
		BinaryWriter::Write(value.X);
		BinaryWriter::Write(value.Y);
		BinaryWriter::Write(value.Z);
		BinaryWriter::Write(value.W);
	}
}