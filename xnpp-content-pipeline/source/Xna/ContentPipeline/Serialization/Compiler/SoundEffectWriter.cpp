#include "Xna/ContentPipeline/Serialization/Compiler/Writers/SoundEffectWriter.hpp"

namespace Xna::Pipeline {
	void SoundEffectWriter::WriteT(ContentWriter& output, const SoundEffectContent* value) {
		if (value == nullptr)
			throw std::runtime_error("value");

		ContentWriter::Base& output1 = output;

		auto formatSize = static_cast<int32_t>(value->Format.size());
		output1.Write(formatSize);

		auto formatData = std::span{ value->Format.data(), static_cast<size_t>(formatSize)};
		output1.Write(formatData);

		auto dataSize = static_cast<int32_t>(value->Data.size());
		output1.Write(dataSize);

		auto dataData = std::span{ value->Data.data(), value->Data.size() };
		output1.Write(dataData);

		output1.Write(value->LoopStart);
		output1.Write(value->LoopLength);
		output1.Write(value->Duration);
	}
}