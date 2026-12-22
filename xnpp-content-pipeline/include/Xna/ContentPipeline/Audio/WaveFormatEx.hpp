#pragma once

#include <cstdint>

namespace Xna::Pipeline {
	//desliga o padding automático que o compilador insere em structs para alinhamento de memória,
	//os campos ficam exatamente na ordem e nos offsets esperados, sem bytes extras.
#pragma pack(push, 1)
	struct WaveFormatEx {
		//wFormatTag
		uint16_t FormatTag{ 0 };
		//nChannels
		uint16_t Channels{ 0 };
		//nSamplesPerSec
		uint32_t SampleRate{ 0 };
		//nAvgBytesPerSec
		uint32_t AvgBytesPerSec{ 0 };
		//nBlockAlign
		uint16_t BlockAlign{ 0 };
		//wBitsPerSample
		uint16_t BitsPerSample{ 0 };
		//cbSize
		uint16_t ExtraBytes{ 0 };
	};
#pragma pack(pop)
}