#pragma once

#include <Xna/Framework/Graphics/Graphics.hpp>

namespace Xna {
	//Holds the settings for creating a graphics device on Windows.
	class GraphicsDeviceInformation {
	public:
		//Initializes a new instance of this class.
		GraphicsDeviceInformation() = default;

		//Specifies which graphics adapter to create the device on.
		GraphicsAdapter* Adapter;
		//Specifies the presentation parameters to use when creating a graphics device.
		Xna::PresentationParameters PresentationParameters;

		bool operator==(const GraphicsDeviceInformation& other) const noexcept = default;
	};
}
