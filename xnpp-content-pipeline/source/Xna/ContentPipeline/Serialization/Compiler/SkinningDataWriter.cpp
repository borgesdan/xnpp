#include "Xna/ContentPipeline/Serialization/Compiler/Writers/SkinningDataWriter.hpp"
#include <stdexcept>

namespace Xna::Pipeline {
	void SkinningDataWriter::WriteT(ContentWriter& output, const SkinningData* value) {
		if (value == nullptr) {
			throw std::invalid_argument("SkinningData value is null.");
		}

		BinaryWriter& bin = output;

		// 1. AnimationClips
		bin.Write(static_cast<uint32_t>(value->AnimationClips.size()));
		for (const auto& [clipName, clip] : value->AnimationClips) {
			output.WriteObject(&clipName);
			bin.Write(clip.DurationTicks);

			bin.Write(static_cast<uint32_t>(clip.Keyframes.size()));
			for (const auto& kf : clip.Keyframes) {
				bin.Write(kf.Bone);
				bin.Write(kf.TimeTicks);
				output.Write(kf.Transform);
			}
		}

		// 2. BindPose
		bin.Write(static_cast<uint32_t>(value->BindPose.size()));
		for (const auto& m : value->BindPose) {
			output.Write(m);
		}

		// 3. InverseBindPose
		bin.Write(static_cast<uint32_t>(value->InverseBindPose.size()));
		for (const auto& m : value->InverseBindPose) {
			output.Write(m);
		}

		// 4. SkeletonHierarchy
		bin.Write(static_cast<uint32_t>(value->SkeletonHierarchy.size()));
		for (int32_t parentIndex : value->SkeletonHierarchy) {
			bin.Write(parentIndex);
		}
	}
}