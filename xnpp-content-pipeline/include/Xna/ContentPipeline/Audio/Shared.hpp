#pragma once

namespace Xna::Pipeline {
	enum class ConversionFormat
	{
		Pcm,
		Adpcm,
		WindowsMedia,
		Xma,
	};

	enum class AudioFileType
	{
		Wav,
		Mp3,
		Wma,
		Ogg,
	};

	//Low(96 kbps) Medium(128 kbps) Best(192 kbps)
	enum class ConversionQuality
	{
		//Low(96 kbps)
		Low,
		//Medium(128 kbps)
		Medium,
		//Best(192 kbps)
		Best,
	};
}