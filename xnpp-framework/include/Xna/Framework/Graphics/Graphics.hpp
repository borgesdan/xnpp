#pragma once

#include <algorithm>
#include <any>
#include <map>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <type_traits>
#include <vector>
#include <Xna/CSharp/Collection.hpp>
#include <Xna/CSharp/Event.hpp>
#include <Xna/CSharp/IO.hpp>
#include <Xna/Framework/Framework.hpp>
#include <Xna/Macros/CoreAssert.hpp>
#include <Xna/Macros/Utils.hpp>

//////////////////////////////////////////////////////////////////
// ENUMS														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Identifies the set of supported devices for the game based on device capabilities.
	enum class GraphicsProfile {
		//Use a limited set of graphic features and capabilities, allowing the game to support the widest variety of devices, including all Windows-based computers and Windows Phone.
		Reach,
		//Use the largest available set of graphic features and capabilities to target devices, such as an Xbox 360 console and a Windows-based computer, that have more enhanced graphic capabilities.
		HiDef,
	};

	//Defines the format of data in a depth-stencil buffer. 
	enum class DepthFormat {
		//Do not create a depth buffer.
		None,
		//A buffer that contains 16-bits of depth data.
		Depth16,
		//A buffer that contains 24-bits of depth data.
		Depth24,
		//A 32 bit buffer that contains 24 bits of depth data and 8 bits of stencil data.
		Depth24Stencil8,

		//A 32 bit buffer, greater accuracy (floating point) and better depth distribution (reduces z-fighting at longer distances)
		Depth32
	};

	//Defines various types of surface formats. 
	enum class SurfaceFormat {
		//(Unsigned format) 32-bit ARGB pixel format with alpha, using 8 bits per channel.
		Color = 0,
		//(Unsigned format) 16-bit BGR pixel format with 5 bits for blue, 6 bits for green, and 5 bits for red.
		Bgr565 = 1,
		//(Unsigned format) 16-bit BGRA pixel format where 5 bits are reserved for each color and 1 bit is reserved for alpha.
		Bgra5551 = 2,
		//(Unsigned format) 16-bit BGRA pixel format with 4 bits for each channel.
		Bgra4444 = 3,
		//DXT1 compression texture format. 
		//The runtime will not allow an application to create a surface using a DXTn format unless the surface dimensions are multiples of 4.
		//This applies to offscreen-plain surfaces, render targets, 2D textures, cube textures, and volume textures.
		Dxt1 = 4,
		//DXT3 compression texture format.
		//The runtime will not allow an application to create a surface using a DXTn format unless the surface dimensions are multiples of 4.
		//This applies to offscreen-plain surfaces, render targets, 2D textures, cube textures, and volume textures.
		Dxt3 = 5,
		//DXT5 compression texture format.
		//The runtime will not allow an application to create a surface using a DXTn format unless the surface dimensions are multiples of 4.
		//This applies to offscreen-plain surfaces, render targets, 2D textures, cube textures, and volume textures.
		Dxt5 = 6,
		//Signed format) 16-bit bump-map format using 8 bits each for u and v data.
		NormalizedByte2 = 7,
		//Signed format) 32-bit bump-map format using 8 bits for each channel.
		NormalizedByte4 = 8,
		//(Unsigned format) 32-bit RGBA pixel format using 10 bits for each color and 2 bits for alpha.
		Rgba1010102 = 9,
		//Unsigned format) 32-bit pixel format using 16 bits each for red and green. 
		Rg32 = 10,
		//(Unsigned format) 64-bit RGBA pixel format using 16 bits for each component.
		Rgba64 = 11,
		//(Unsigned format) 8-bit alpha only.
		Alpha8 = 12,
		//(IEEE format) 32-bit float format using 32 bits for the red channel.
		Single = 13,
		//(IEEE format) 64-bit float format using 32 bits for the red channel and 32 bits for the green channel.
		Vector2 = 14,
		//(IEEE format) 128-bit float format using 32 bits for each channel (alpha, blue, green, red).
		Vector4 = 15,
		//(Floating-point format) 16-bit float format using 16 bits for the red channel.
		HalfSingle = 16,
		//(Floating-point format) 32-bit float format using 16 bits for the red channel and 16 bits for the green channel.
		HalfVector2 = 17,
		//(Floating-point format) 64-bit float format using 16 bits for each channel (alpha, blue, green, red).
		HalfVector4 = 18,
		//(Floating-point format) for high dynamic range data.
		HdrBlendable = 19,
		//Not implemented.
		Unknown,
	};
}

//////////////////////////////////////////////////////////////////
// VIEWPORT														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Defines the window dimensions of a render-target surface onto which a 3D volume projects. 
	struct Viewport final {
		//Gets or sets the pixel coordinate of the upper-left corner of the viewport on the render-target surface.
		float X{ 0 };
		//Gets or sets the pixel coordinate of the upper-left corner of the viewport on the render-target surface.
		float Y{ 0 };
		//Gets or sets the width dimension of the viewport on the render-target surface, in pixels.
		float Width{ 0 };
		//Gets or sets the height dimension of the viewport on the render-target surface, in pixels.
		float Height{ 0 };
		//Gets or sets the minimum depth of the clip volume.
		float MinDepth{ 0 };
		//Gets or sets the maximum depth of the clip volume.
		float MaxDepth{ 1.0F };

		//Initializes a new instance of Viewport.
		constexpr Viewport() = default;

		//Initializes a new instance of Viewport.
		constexpr Viewport(float X, float Y, float Width, float Height, float MinDepth, float MaxDepth)
			: X(X), Y(Y), Width(Width), Height(Height), MinDepth(MinDepth), MaxDepth(MaxDepth) {}

		//Initializes a new instance of Viewport.
		constexpr Viewport(Rectangle const& bounds)
			: X(static_cast<float>(bounds.X)), Y(static_cast<float>(bounds.Y)), Width(static_cast<float>(bounds.Width)), Height(static_cast<float>(bounds.Height)) {}

		constexpr bool operator==(const Viewport& other) const = default;

		//Gets or sets the size of this resource.
		constexpr Rectangle Bounds() const {
			return {
				static_cast<int32_t>(X),
				static_cast<int32_t>(Y),
				static_cast<int32_t>(Width),
				static_cast<int32_t>(Height),
			};
		}

		//Gets or sets the size of this resource.
		constexpr void Bounds(Rectangle const& value) {
			X = static_cast<float>(value.X);
			Y = static_cast<float>(value.Y);
			Width = static_cast<float>(value.Width);
			Height = static_cast<float>(value.Height);
		}

		//Projects a 3D vector from object space into screen space.
		constexpr Vector3 Project(Vector3 const& source, Matrix const& projection, Matrix const& view, Matrix const& world) const {
			const auto matrix = Matrix::Multiply(Matrix::Multiply(world, view), projection);
			auto vector3 = Vector3::Transform(source, matrix);

			const auto a = (source.X * matrix.M14 + source.Y * matrix.M24 + source.Z * matrix.M34) + matrix.M44;

			if (!Viewport::WithinEpsilon(a, 1.0f))
				vector3 = vector3 / a;

			vector3.X = ((vector3.X + 1.0f) * 0.5f) * Width + X;
			vector3.Y = ((-vector3.Y + 1.0f) * 0.5f) * Height + Y;
			vector3.Z = vector3.Z * (MaxDepth - MinDepth) + MinDepth;
			return vector3;
		}

		//Converts a screen space point into a corresponding point in world space.
		constexpr Vector3 Unproject(Vector3 source, Matrix projection, Matrix view, Matrix world) const {
			const auto matrix = Matrix::Invert(Matrix::Multiply(Matrix::Multiply(world, view), projection));
			source.X = ((source.X - X) / Width * 2.0f - 1.0f);
			source.Y = -((source.Y - Y) / Height * 2.0f - 1.0f);
			source.Z = ((source.Z - MinDepth) / (MaxDepth - MinDepth));
			auto vector3 = Vector3::Transform(source, matrix);

			const auto a = (source.X * matrix.M14 + source.Y * matrix.M24 + source.Z * matrix.M34) + matrix.M44;

			if (!Viewport::WithinEpsilon(a, 1.0f))
				vector3 = vector3 / a;

			return vector3;
		}

		constexpr float AspectRatio() const noexcept {
			if (Height != 0 && Width != 0) {
				return static_cast<float>(Width) / static_cast<float>(Height);
			}
			return 0.0f;
		}

	private:
		static constexpr bool WithinEpsilon(float a, float b) {
			const auto num = a - b;
			return -1.4012984643248171E-45 <= static_cast<double>(num)
				&& static_cast<double>(num) <= 1.4012984643248171E-45;
		}
	};
}

//////////////////////////////////////////////////////////////////
// BLEND STATE													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Defines color blending factors.
	enum class Blend {
		//Each component of the color is multiplied by (0, 0, 0, 0). 
		Zero,
		//Each component of the color is multiplied by (1, 1, 1, 1)
		One,
		//Each component of the color is multiplied by the source color. This can be represented as (Rs, Gs, Bs, As), 
		// where R, G, B, and A respectively stand for the red, green, blue, and alpha source values. 
		SourceColor,
		//Each component of the color is multiplied by the inverse of the source color. 
		//This can be represented as (1 − Rs, 1 − Gs, 1 − Bs, 1 − As) where R, G, B, and A respectively stand for the red, green, blue, and alpha destination values. 
		InverseSourceColor,
		//Each component of the color is multiplied by the alpha value of the source. 
		//This can be represented as (As, As, As, As), where As is the alpha source value. 
		SourceAlpha,
		//Each component of the color is multiplied by the inverse of the alpha value of the source. 
		//This can be represented as (1 − As, 1 − As, 1 − As, 1 − As), where As is the alpha destination value. 
		InverseSourceAlpha,
		//Each component of the color is multiplied by the alpha value of the destination.
		//This can be represented as (Ad, Ad, Ad, Ad), where Ad is the destination alpha value. 
		DestinationAlpha,
		//Each component of the color is multiplied by the inverse of the destination color.
		//This can be represented as (1 − Rd, 1 − Gd, 1 − Bd, 1 − Ad), where Rd, Gd, Bd, and Ad respectively stand for the red, green, blue, and alpha destination values.
		InverseDestinationAlpha,
		//Each component color is multiplied by the destination color.
		//This can be represented as (Rd, Gd, Bd, Ad), where R, G, B, and A respectively stand for red, green, blue, and alpha destination values. 
		DestinationColor,
		//Each component of the color is multiplied by the inverse of the destination color.
		// This can be represented as (1 − Rd, 1 − Gd, 1 − Bd, 1 − Ad), where Rd, Gd, Bd, and Ad respectively stand for the red, green, blue, and alpha destination values. 
		InverseDestinationColor,
		//Each component of the color is multiplied by either the alpha of the source color, or the inverse of the alpha of the source color, whichever is greater.
		// This can be represented as (f, f, f, 1), where f = min(A, 1 − Ad). 
		SourceAlphaSaturation,
		//Each component of the color is multiplied by a constant set in BlendFactor. 
		BlendFactor,
		//Each component of the color is multiplied by the inverse of a constant set in BlendFactor. 
		InverseBlendFactor,
	};

	//Defines how to combine a source color with the destination color already on the render target for color blending.
	enum class BlendFunction {
		//The result is the destination added to the source.
		//Result = (Source Color * Source Blend) + (Destination Color * Destination Blend)
		Add = 0,
		//The result is the destination subtracted from the source.
		//Result = (Source Color * Source Blend) −(Destination Color * Destination Blend)
		Subtract = 1,
		//The result is the source subtracted from the destination.
		//Result = (Destination Color * Destination Blend) −(Source Color * Source Blend)
		ReverseSubtract = 2,
		//The result is the minimum of the source and destination.
		//Result = min((Source Color * Source Blend), (Destination Color * Destination Blend))
		Min = 3,
		//The result is the maximum of the source and destination.
		//Result = max((Source Color * Source Blend), (Destination Color * Destination Blend))
		Max = 4,
	};

	//Defines the color channels that can be chosen for a per-channel write to a render target color buffer. 
	enum class ColorWriteChannels {
		//No channel selected.
		None = 1 << 0,
		//Red channel of a buffer.
		Red = 1 << 1,
		//Green channel of a buffer.
		Green = 1 << 2,
		//Blue channel of a buffer.
		Blue = 1 << 3,
		//Alpha channel of a buffer.
		Alpha = 1 << 4,
		//All buffer channels.
		All = Red | Green | Blue | Alpha,
	};

	//Contains blend state for the device. 
	struct BlendState {
	public:
		//Creates an instance of the BlendState class with default values, using additive color and alpha blending.
		constexpr BlendState() = default;

		//A built-in state object with settings for opaque blend,
		//that is overwriting the source with the destination data.
		static constexpr BlendState Opaque() noexcept {
			return BlendState(Blend::One, Blend::Zero, Blend::One, Blend::Zero);
		}
		//A built-in state object with settings for alpha blend, 
		//that is blending the source and destination data using alpha.
		static constexpr BlendState AlphaBlend() noexcept {
			return BlendState(Blend::One, Blend::InverseSourceAlpha, Blend::One, Blend::InverseSourceAlpha);
		}

		//A built-in state object with settings for additive blend, 
		//that is adding the destination data to the source data without using alpha.
		static constexpr BlendState Additive() noexcept {
			return BlendState(Blend::SourceAlpha, Blend::One, Blend::SourceAlpha, Blend::One);
		}

		//A built-in state object with settings for blending with non-premultipled alpha, 
		//that is blending source and destination data using alpha while assuming the color data contains no alpha information.
		static constexpr BlendState NonPremultiplied() noexcept {
			return BlendState(Blend::SourceAlpha, Blend::InverseSourceAlpha, Blend::SourceAlpha, Blend::InverseSourceAlpha);
		}

		//Gets or sets the arithmetic operation when blending alpha values. The default is BlendFunction.Add. 
		BlendFunction AlphaBlendFunction{ BlendFunction::Add };
		//Gets or sets the blend factor for the destination alpha, which is the percentage of the destination alpha included
		//in the blended result. The default is Blend.One. 
		Blend AlphaDestinationBlend{ Blend::One };
		//Gets or sets the alpha blend factor. The default is Blend.One. 
		Blend AlphaSourceBlend{ Blend::One };
		//Gets or sets the arithmetic operation when blending color values. The default is BlendFunction.Add. 
		BlendFunction ColorBlendFunction{ BlendFunction::Add };
		//Gets or sets the blend factor for the destination color. The default is Blend.One. 
		Blend ColorDestinationBlend{ Blend::One };
		//Gets or sets the blend factor for the source color. The default is Blend.One. 
		Blend ColorSourceBlend{ Blend::One };

		//Gets or sets which color channels (RGBA) are enabled for writing during color blending. 
		// The default value is ColorWriteChannels.All.
		Xna::ColorWriteChannels ColorWriteChannels{ ColorWriteChannels::All };
		//Gets or sets which color channels (RGBA) are enabled for writing during color blending. 
		// The default value is ColorWriteChannels.All.
		Xna::ColorWriteChannels ColorWriteChannels1{ ColorWriteChannels::All };
		//Gets or sets which color channels (RGBA) are enabled for writing during color blending. 
		// The default value is ColorWriteChannels.All.
		Xna::ColorWriteChannels ColorWriteChannels2{ ColorWriteChannels::All };
		//Gets or sets which color channels (RGBA) are enabled for writing during color blending. 
		// The default value is ColorWriteChannels.All.
		Xna::ColorWriteChannels ColorWriteChannels3{ ColorWriteChannels::All };
		//Gets or sets a bitmask which defines which samples can be written during multisampling. The default is 0xffffffff.
		int32_t MultiSampleMask{ static_cast<int32_t>(0xffffffff) };
		//Gets or sets the four-component (RGBA) blend factor for alpha blending.
		Color BlendFactor{ Color::White() };

		constexpr bool operator==(BlendState const& other) const noexcept = default;

		constexpr bool IsOpaque() const noexcept {
			return ColorSourceBlend == Blend::One
				&& ColorDestinationBlend == Blend::Zero
				&& AlphaSourceBlend == Blend::One
				&& AlphaDestinationBlend == Blend::Zero;
		}

		constexpr bool IsAlphaBlend() const noexcept {
			return ColorSourceBlend == Blend::One
				&& ColorDestinationBlend == Blend::InverseSourceAlpha
				&& AlphaSourceBlend == Blend::One
				&& AlphaDestinationBlend == Blend::InverseSourceAlpha;
		}

		constexpr bool IsAdditive() const noexcept {
			return ColorSourceBlend == Blend::SourceAlpha
				&& ColorDestinationBlend == Blend::One
				&& AlphaSourceBlend == Blend::SourceAlpha
				&& AlphaDestinationBlend == Blend::One;
		}

		constexpr bool IsNonPremultiplied() const noexcept {
			return ColorSourceBlend == Blend::SourceAlpha
				&& ColorDestinationBlend == Blend::InverseSourceAlpha
				&& AlphaSourceBlend == Blend::SourceAlpha
				&& AlphaDestinationBlend == Blend::InverseSourceAlpha;
		}

	private:
		constexpr BlendState(Blend colorSrcBlend, Blend colorDestBlend, Blend alphaSrcBlend, Blend alphaDestBlend)
			noexcept : ColorSourceBlend(colorSrcBlend), ColorDestinationBlend(colorDestBlend),
			AlphaSourceBlend(alphaSrcBlend), AlphaDestinationBlend(alphaDestBlend) {}
	};
}

//////////////////////////////////////////////////////////////////
// DEPTH STENCIL STATE											//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Defines stencil buffer operations.
	enum class StencilOperation
	{
		//Does not update the stencil-buffer entry. This is the default value.
		Keep,
		//Sets the stencil-buffer entry to 0.
		Zero,
		//Replaces the stencil-buffer entry with a reference value.
		Replace,
		//Increments the stencil-buffer entry, clamping to the maximum value.
		IncrementSaturation,
		//Decrements the stencil-buffer entry, clamping to 0.
		DecrementSaturation,
		//Inverts the bits in the stencil-buffer entry.
		Invert,
		//Increments the stencil-buffer entry, wrapping to 0 if the new value exceeds the maximum value.
		Increment,
		//Decrements the stencil-buffer entry, wrapping to the maximum value if the new value is less than 0.
		Decrement,
	};

	//Defines comparison functions that can be chosen for alpha, stencil, or depth-buffer tests. 
	enum class CompareFunction {
		//Always fail the test.
		Never,
		//Accept the new pixel if its value is less than the value of the current pixel.
		Less,
		//Accept the new pixel if its value is equal to the value of the current pixel.
		Equal,
		//Accept the new pixel if its value is less than or equal to the value of the current pixel.
		LessEqual,
		//Accept the new pixel if its value is greater than the value of the current pixel. 
		Greater,
		//Accept the new pixel if its value does not equal the value of the current pixel.
		NotEqual,
		//Accept the new pixel if its value is greater than or equal to the value of the current pixel.
		GreaterEqual,
		//Always pass the test.
		Always
	};

	//Contains depth-stencil state for the device. 
	struct DepthStencilState {
	public:
		//Creates an instance of DepthStencilState with default values.
		constexpr DepthStencilState() = default;

		//A built-in state object with default settings for using a depth stencil buffer.
		static constexpr DepthStencilState Default() {
			return DepthStencilState(true, true);
		}
		//A built-in state object with settings for enabling a read-only depth stencil buffer.
		static constexpr DepthStencilState DepthRead() {
			return DepthStencilState(true, false);
		}
		//A built-in state object with settings for not using a depth stencil buffer.
		static constexpr DepthStencilState None() {
			return DepthStencilState(false, false);
		}

		//Gets or sets the stencil operation to perform if the stencil test passes and the depth-buffer test fails for a counterclockwise triangle.
		//The default is StencilOperation.Keep. 
		StencilOperation CounterClockwiseStencilDepthBufferFail{ StencilOperation::Keep };
		//Gets or sets the stencil operation to perform if the stencil test fails for a counterclockwise triangle. 
		//The default is StencilOperation.Keep.
		StencilOperation CounterClockwiseStencilFail{ StencilOperation::Keep };
		//Gets or sets the comparison function to use for counterclockwise stencil tests. The default is CompareFunction.Always. 
		CompareFunction CounterClockwiseStencilFunction{ CompareFunction::Always };
		//Gets or sets the stencil operation to perform if the stencil and depth-tests pass for a counterclockwise triangle. 
		//The default is StencilOperation.Keep. 
		StencilOperation CounterClockwiseStencilPass{ StencilOperation::Keep };
		//Enables or disables depth buffering. The default is true.
		bool DepthBufferEnable{ true };
		//Gets or sets the comparison function for the depth-buffer test. The default is CompareFunction.LessEqual
		CompareFunction DepthBufferFunction{ CompareFunction::LessEqual };
		//Enables or disables writing to the depth buffer. The default is true. 
		bool DepthBufferWriteEnable{ true };
		//Specifies a reference value to use for the stencil test. The default is 0.
		int32_t ReferenceStencil{ 0 };
		//Gets or sets stencil enabling. The default is false.
		bool StencilEnable{ false };
		//Gets or sets the stencil operation to perform if the stencil test fails. The default is StencilOperation.Keep. 
		StencilOperation StencilFail{ StencilOperation::Keep };
		//Gets or sets the comparison function for the stencil test. The default is CompareFunction.Always. 
		CompareFunction StencilFunction{ CompareFunction::Always };
		//Gets or sets the mask applied to the reference value and each stencil buffer entry to determine the significant bits for the stencil test.
		//The default mask is Int32.MaxValue. 
		int32_t StencilMask{ 0x7FFFFFFF };
		//Gets or sets the write mask applied to values written into the stencil buffer. The default mask is Int32.MaxValue. 
		int32_t StencilWriteMask{ 0x7FFFFFFF };
		//Gets or sets the stencil operation to perform if the stencil test passes. The default is StencilOperation.Keep. 
		StencilOperation StencilPass{ StencilOperation::Keep };
		//Gets or sets the stencil operation to perform if the stencil test passes and the depth-test fails. The default is StencilOperation.Keep. 
		StencilOperation StencilDepthBufferFail{ StencilOperation::Keep };
		//Enables or disables two-sided stenciling. The default is false.
		bool TwoSidedStencilMode{ true };

		constexpr bool operator==(DepthStencilState const& other) const noexcept = default;

	private:
		constexpr DepthStencilState(bool dbEnable, bool dbwEnable)
			:DepthBufferEnable(dbEnable), DepthBufferWriteEnable(dbwEnable) {}
	};
}

//////////////////////////////////////////////////////////////////
// RASTERIZER STATE												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Defines winding orders that may be used to identify back faces for culling. 
	enum class CullMode {
		//Do not cull back faces. 
		None,
		//Cull back faces with clockwise vertices. 
		CullClockwiseFace,
		//Cull back faces with counterclockwise vertices. 
		CullCounterClockwiseFace,
	};

	//Describes options for filling the vertices and lines that define a primitive. 
	enum class FillMode
	{
		//Draw lines connecting the vertices that define a primitive face.
		WireFrame,
		//Draw solid faces for each primitive.
		Solid,
	};

	//Contains rasterizer state, which determines how to convert vector data (shapes) into raster data (pixels). 
	class RasterizerState {
	public:
		constexpr RasterizerState() = default;

		//Specifies the conditions for culling or removing triangles. The default value is CullMode.CounterClockwise. 
		Xna::CullMode CullMode{ Xna::CullMode::None };
		//The fill mode, which defines how a triangle is filled during rendering. The default is FillMode.Solid. 
		Xna::FillMode FillMode{ Xna::FillMode::Solid };
		//Enables or disables multisample antialiasing. The default is true. 
		bool MultiSampleAntiAlias{ true };
		//Sets or retrieves the depth bias for polygons, which is the amount of bias to apply to the depth of a primitive
		//to alleviate depth testing problems for primitives of similar depth. The default value is 0. 
		float DepthBias{ 0 };
		//Gets or sets a bias value that takes into account the slope of a polygon. This bias value is applied to coplanar primitives 
		// to reduce aliasing and other rendering artifacts caused by z-fighting. The default is 0. 
		float SlopeScaleDepthBias{ 0 };
		//Enables or disables scissor testing. The default is false. 
		bool ScissorTestEnable{ false };

		//A built-in state object with settings for not culling any primitives.
		static constexpr RasterizerState CullNone() {
			return RasterizerState(Xna::CullMode::None, Xna::FillMode::Solid);
		}
		//A built-in state object with settings for culling primitives with clockwise winding order.
		static constexpr RasterizerState CullClockwise() {
			return RasterizerState(Xna::CullMode::CullClockwiseFace, Xna::FillMode::Solid);
		}
		//A built-in state object with settings for culling primitives with counter-clockwise winding order.
		static constexpr RasterizerState CullCounterClockwise() {
			return RasterizerState(Xna::CullMode::CullCounterClockwiseFace, Xna::FillMode::Solid);
		}

		constexpr bool operator==(RasterizerState const& other) const noexcept = default;

	private:
		constexpr RasterizerState(Xna::CullMode cullMode, Xna::FillMode fillMode)
			: CullMode(cullMode), FillMode(fillMode) {}
	};
}

//////////////////////////////////////////////////////////////////
// SAMPLER STATE												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Defines filtering types during texture sampling. 
	enum class TextureFilter {
		//Use linear filtering.
		Linear,
		//Use point filtering.
		Point,
		//Use anisotropic filtering.
		Anisotropic,
		//Use linear filtering to shrink or expand, and point filtering between mipmap levels (mip).
		LinearMipPoint,
		//Use point filtering to shrink (minify) or expand (magnify), and linear filtering between mipmap levels.
		PointMipLinear,
		//Use linear filtering to shrink, point filtering to expand, and linear filtering between mipmap levels.
		MinLinearMagPointMipLinear,
		//Use linear filtering to shrink, point filtering to expand, and point filtering between mipmap levels.
		MinLinearMagPointMipPoint,
		//Use point filtering to shrink, linear filtering to expand, and linear filtering between mipmap levels.
		MinPointMagLinearMipLinear,
		//Use point filtering to shrink, linear filtering to expand, and point filtering between mipmap levels.
		MinPointMagLinearMipPoint,
	};

	//Defines modes for addressing texels using texture coordinates that are outside of the typical range of 0.0 to 1.0.
	enum class TextureAddressMode {
		//Tile the texture at every integer junction.
		//For example, for u values between 0 and 3, the texture is repeated three times; no mirroring is performed. 
		Wrap,
		//Similar to Wrap, except that the texture is flipped at every integer junction. 
		//For u values between 0 and 1, for example, the texture is addressed normally; between 1 and 2, the texture is flipped (mirrored); between 2 and 3, the texture is normal again, and so on.
		Mirror,
		//Texture coordinates outside the range [0.0, 1.0] are set to the texture color at 0.0 or 1.0, respectively.
		Clamp,
		//Texture coordinates outside the range [0.0, 1.0] are set to the border color specified.
		Border,
	};

	//Contains sampler state, which determines how to sample texture data. 
	struct SamplerState {
	public:
		constexpr SamplerState() = default;

		//Gets or sets the maximum anisotropy. The default value is 0.
		uint32_t MaxAnisotropy{ 0 };
		//Gets or sets the type of filtering during sampling.
		TextureFilter Filter{ TextureFilter::Linear };
		//Gets or sets the texture-address mode for the u-coordinate.
		TextureAddressMode AddressU{ TextureAddressMode::Wrap };
		//Gets or sets the texture-address mode for the v-coordinate.
		TextureAddressMode AddressV{ TextureAddressMode::Wrap };
		//Gets or sets the texture-address mode for the w-coordinate.
		TextureAddressMode AddressW{ TextureAddressMode::Wrap };
		//Gets or sets the mipmap LOD bias. The default value is 0. 
		float MipMapLevelOfDetailBias{ 0 };
		//Gets or sets the level of detail (LOD) index of the largest map to use. 
		float MaxMipLevel{ 0 };
		//Gets or sets the level of detail (LOD) index of the smaller map to use. 
		float MinMipLevel{ 0 };

		//Contains default state for point filtering and texture coordinate wrapping.
		static constexpr SamplerState PointWrap() {
			return SamplerState(TextureFilter::Point, TextureAddressMode::Wrap);
		}
		//Contains default state for point filtering and texture coordinate clamping.
		static constexpr SamplerState PointClamp() {
			return SamplerState(TextureFilter::Point, TextureAddressMode::Clamp);
		}
		//Contains default state for linear filtering and texture coordinate wrapping.
		static constexpr SamplerState LinearWrap() {
			return SamplerState(TextureFilter::Linear, TextureAddressMode::Wrap);
		}
		//Contains default state for linear filtering and texture coordinate clamping.
		static constexpr SamplerState LinearClamp() {
			return SamplerState(TextureFilter::Linear, TextureAddressMode::Clamp);
		}
		//Contains default state for anisotropic filtering and texture coordinate wrapping.
		static constexpr SamplerState AnisotropicWrap() {
			return SamplerState(TextureFilter::Anisotropic, TextureAddressMode::Wrap);
		}
		//Contains default state for anisotropic filtering and texture coordinate clamping.
		static constexpr SamplerState AnisotropicClamp() {
			return SamplerState(TextureFilter::Anisotropic, TextureAddressMode::Clamp);
		}

		constexpr bool operator==(const SamplerState& other) const noexcept = default;

	private:
		constexpr SamplerState(TextureFilter filter, TextureAddressMode uvw)
			:Filter(filter), AddressU(uvw), AddressV(uvw), AddressW(uvw) {}
	};

	//Collection of SamplerState objects. 
	using SamplerStateCollection = std::vector<SamplerState>;
}

//////////////////////////////////////////////////////////////////
// INDEX BUFFER													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Specifies special usage of the buffer contents.
	enum class BufferUsage
	{
		//Indicates that the vertex buffer is not used.
		None = 0,
		//Indicates that the application only writes to the vertex buffer. 
		//If specified, the driver chooses the best memory location for efficient writing and rendering. 
		//Attempts to read from a write-only vertex buffer fail.
		WriteOnly = 1,
	};

	enum class IndexElementSize
	{
		SixteenBits = 2,
		ThirtyTwoBits = 4,
	};

	enum class SetDataOptions
	{
		None = 0,
		Discard = 1,
		NoOverwrite = 2,
	};

	// Forward declarations / stubs esperados da sua engine
	class GraphicsDevice;

	//Describes the rendering order of the vertices in a vertex buffer.
	class XNPP_API IndexBuffer {
	public:
		IndexBuffer() = default;

		IndexBuffer(GraphicsDevice& device, size_t sizeOfIndexType, size_t indexCount, Xna::BufferUsage usage = Xna::BufferUsage::WriteOnly)
			: IndexBuffer(device,
				sizeOfIndexType == 4 ? IndexElementSize::ThirtyTwoBits : IndexElementSize::SixteenBits,
				indexCount, usage, false) {}

		IndexBuffer(GraphicsDevice& device, Xna::IndexElementSize indexElementSize, size_t indexCount, Xna::BufferUsage usage = Xna::BufferUsage::WriteOnly)
			: IndexBuffer(device, indexElementSize, indexCount, usage, false) {}

		virtual ~IndexBuffer() = default;

		// Equivalente ao GraphicsResource.Dispose() do XNA para liberação imediata
		void Dispose() { m_impl.reset(); }
		bool IsDisposed() const { return m_impl == nullptr; }

		void Bind(uint32_t firstIndex, uint32_t numIndices) const;

		Xna::BufferUsage BufferUsage() const;
		Xna::IndexElementSize IndexElementSize() const;
		size_t IndexCount() const;

		template<typename T>
		void SetData(std::span<const T> data) {
			SetData(0, data, 0, data.size());
		}

		template<typename T>
		void SetData(size_t offsetInBytes, std::span<const T> data, size_t startIndex, size_t elementCount) {
			InternalSetData(offsetInBytes, data.data(), startIndex, elementCount, sizeof(T), SetDataOptions::None);
		}

		template<typename T>
		void GetData(size_t offsetInBytes, std::span<T> data, size_t startIndex, size_t elementCount) const {
			InternalGetData(offsetInBytes, data.data(), startIndex, elementCount, sizeof(T));
		}

		//Público para permitir poliformismo
		struct Impl;
		explicit IndexBuffer(std::shared_ptr<Impl> impl) : m_impl(std::move(impl)) {}

	protected:
		IndexBuffer(
			GraphicsDevice& device,
			Xna::IndexElementSize elementSize,
			size_t indexCount,
			Xna::BufferUsage usage,
			bool isDynamic);

		void InternalSetData(size_t offsetInBytes, const void* data, size_t startIndex, size_t elementCount, size_t dataElementSize, SetDataOptions options);
		void InternalGetData(size_t offsetInBytes, void* data, size_t startIndex, size_t elementCount, size_t dataElementSize) const;

		std::shared_ptr<Impl> m_impl;
	};

	//Describes the rendering order of the vertices in a vertex buffer. 
	//Use DynamicIndexBuffer for storing indices for dynamic vertices and IndexBuffer for indices of non-dynamic arrays.
	class DynamicIndexBuffer final : public IndexBuffer {
	public:
		DynamicIndexBuffer() = default;

		DynamicIndexBuffer(GraphicsDevice& graphicsDevice, size_t sizeOfIndexType, size_t indexCount, Xna::BufferUsage usage = Xna::BufferUsage::WriteOnly)
			: IndexBuffer(graphicsDevice,
				sizeOfIndexType == 4 ? IndexElementSize::ThirtyTwoBits : IndexElementSize::SixteenBits,
				indexCount, usage, true) {}

		DynamicIndexBuffer(GraphicsDevice& graphicsDevice, Xna::IndexElementSize indexElementSize, size_t indexCount, Xna::BufferUsage usage = Xna::BufferUsage::WriteOnly)
			: IndexBuffer(graphicsDevice, indexElementSize, indexCount, usage, true) {}

		template<typename T>
		void SetData(size_t offsetInBytes, std::span<const T> data, size_t startIndex, size_t elementCount, SetDataOptions options) {
			InternalSetData(offsetInBytes, data.data(), startIndex, elementCount, sizeof(T), options);
		}
	};
}

//////////////////////////////////////////////////////////////////
// VERTEX BUFFER												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Defines vertex element formats.
	enum class VertexElementFormat
	{
		//Single - component, 32 - bit floating - point, expanded to(float, 0, 0, 1).
		Single,
		//Two-component, 32-bit floating-point, expanded to (float, Float32 value, 0, 1).
		Vector2,
		//Three-component, 32-bit floating point, expanded to (float, float, float, 1).
		Vector3,
		//Four-component, 32-bit floating point, expanded to (float, float, float, float).
		Vector4,
		//Four-component, packed, unsigned byte, mapped to 0 to 1 range. Input is in Int32 format (ARGB) expanded to (R, G, B, A).
		Color,
		//Four-component, unsigned byte.
		Byte4,
		//Two-component, signed short expanded to (value, value, 0, 1).
		Short2,
		//Four-component, signed short expanded to (value, value, value, value).
		Short4,
		//Normalized, two-component, signed short, expanded to (first short/32767.0, second short/32767.0, 0, 1). This type is valid for vertex shader version 2.0 or higher.
		NormalizedShort2,
		//Normalized, four-component, signed short, expanded to (first short/32767.0, second short/32767.0, third short/32767.0, fourth short/32767.0). This type is valid for vertex shader version 2.0 or higher.
		NormalizedShort4,
		//Two-component, 16-bit floating point expanded to (value, value, value, value). This type is valid for vertex shader version 2.0 or higher.
		HalfVector2,
		//Four-component, 16-bit floating-point expanded to (value, value, value, value). This type is valid for vertex shader version 2.0 or higher.
		HalfVector4,
	};

	//Defines usage for vertex elements.
	enum class VertexElementUsage
	{
		//Position data. (Position with UsageIndex = 0 ) specifies the nontransformed position in fixed-function vertex processing and the N-patch tessellator. (Position with UsageIndex = 1) specifies the nontransformed position in the fixed-function vertex shader for skinning.
		Position,
		//Vertex data contains diffuse or specular color. (Color with UsageIndex = 0) specifies the diffuse color in the fixed-function vertex shader and in pixel shaders prior to ps_3_0. (Color with UsageIndex = 1) specifies the specular color in the fixed-function vertex shader and in pixel shaders prior to ps_3_0.
		Color,
		//Texture coordinate data. (TextureCoordinate, n) specifies texture coordinates in fixed-function vertex processing and in pixel shaders prior to ps_3_0. These coordinates can be used to pass user-defined data.
		TextureCoordinate,
		//Vertex normal data. (Normal with UsageIndex = 0) specifies vertex normals for fixed-function vertex processing and the N-patch tessellator. (Normal with UsageIndex = 1) specifies vertex normals for fixed-function vertex processing for skinning.
		Normal,
		//Vertex binormal data.
		Binormal,
		//Vertex tangent data.
		Tangent,
		//Blending indices data. (BlendIndices with UsageIndex = 0) specifies matrix indices for fixed-function vertex processing using indexed paletted skinning.
		BlendIndices,
		//Blending weight data. (BlendWeight with UsageIndex = 0) specifies the blend weights in fixed-function vertex processing.
		BlendWeight,
		//Vertex data contains depth data.
		Depth,
		//Vertex data contains fog data. (Fog with UsageIndex = 0) specifies a fog blend value to use after pixel shading is finished. This flag applies to pixel shaders prior to version ps_3_0.
		Fog,
		//Point size data. (PointSize with UsageIndex = 0) specifies the point-size attribute used by the setup engine of the rasterizer to expand a point into a quad for the point-sprite functionality.
		PointSize,
		// 	Vertex data contains sampler data. (Sample with UsageIndex = 0) specifies the displacement value to look up.
		Sample,
		//Single, positive floating-point value. (TessellateFactor with UsageIndex = 0) specifies a tessellation factor used in the tessellation unit to control the rate of tessellation.
		TessellateFactor,
	};

	//Defines input vertex data to the pipeline.
	struct VertexElement {
		//Initializes a new instance of the VertexElement class.
		constexpr VertexElement(
			uint32_t offset,
			Xna::VertexElementFormat elementFormat,
			Xna::VertexElementUsage elementUsage,
			uint32_t usageIndex) noexcept : Offset(offset), VertexElementFormat(elementFormat),
			VertexElementUsage(elementUsage), UsageIndex(usageIndex) {}

		constexpr VertexElement() noexcept = default;

		constexpr bool operator==(const VertexElement& other) const noexcept = default;

		//Retrieves or sets the offset (if any) from the beginning of the stream to the beginning of the vertex data.
		uint32_t Offset{ 0 };
		//Gets or sets the format of this vertex element.
		Xna::VertexElementFormat VertexElementFormat{ Xna::VertexElementFormat::Single };
		//Gets or sets a value describing how the vertex element is to be used.
		Xna::VertexElementUsage VertexElementUsage{ Xna::VertexElementUsage::Position };
		//Modifies the usage data to allow the user to specify multiple usage types.
		uint32_t UsageIndex{ 0 };
	};

	struct VertexElementValidator {
		XNPP_STATIC_CLASS(VertexElementValidator)

			static constexpr size_t GetTypeSize(VertexElementFormat format) noexcept {
			switch (format)
			{
			case VertexElementFormat::Single:
			case VertexElementFormat::Color:
			case VertexElementFormat::Byte4:
			case VertexElementFormat::Short2:
			case VertexElementFormat::NormalizedShort2:
			case VertexElementFormat::HalfVector2:
				return 4;
			case VertexElementFormat::Vector2:
			case VertexElementFormat::Short4:
			case VertexElementFormat::NormalizedShort4:
			case VertexElementFormat::HalfVector4:
				return 8;
			case VertexElementFormat::Vector3:
				return 12;
			case VertexElementFormat::Vector4:
				return 16;
			default:
				return 0;
			}
		}

		constexpr static size_t GetVertexStride(std::vector<VertexElement> const& elements) {
			size_t vertexStride = 0;
			const auto size = elements.size();

			for (size_t index = 0; index < size; ++index) {
				const auto num = elements[index].Offset + GetTypeSize(elements[index].VertexElementFormat);

				if (vertexStride < num)
					vertexStride = num;
			}
			return vertexStride;
		}

		constexpr static void Validate(uint32_t vertexStride, std::vector<VertexElement> const& elements) {
#if DEBUG || _DEBUG
			XNPP_CORE_ASSERT(!(vertexStride <= 0), "vertexString <= 0");
			XNPP_CORE_ASSERT(!((vertexStride & 3) != 0), "(vertexStride & 3) != 0");

			for (const auto& element : elements) {
				XNPP_CORE_ASSERT(!((int)element.VertexElementUsage < (int)VertexElementUsage::Position || (int)element.VertexElementUsage >(int)VertexElementUsage::TessellateFactor), "Vertex element has bad usage");

				const auto offset = element.Offset;
				const auto typeSize = GetTypeSize(element.VertexElementFormat);

				XNPP_CORE_ASSERT(!(offset + typeSize > vertexStride), "Vertex element outside stride");
				XNPP_CORE_ASSERT(!((offset & 3) != 0), "Vertex element offset not multiple of four");
			}
#endif
		}
	};

	//A vertex declaration, which defines per-vertex data.
	class VertexDeclaration {
	public:
		//Initializes a new instance of the VertexDeclaration class.
		constexpr VertexDeclaration() = default;

		//Initializes a new instance of the VertexDeclaration class.
		constexpr VertexDeclaration(size_t vertexStride, std::vector<VertexElement> elements)
			: elements(std::move(elements)), vertexStride(vertexStride) {
			VertexElementValidator::Validate(static_cast<uint32_t>(vertexStride), this->elements);
		}

		//Initializes a new instance of the VertexDeclaration class.
		constexpr VertexDeclaration(std::vector<VertexElement> elements)
			: elements(std::move(elements)), vertexStride(VertexElementValidator::GetVertexStride(this->elements)) {
			VertexElementValidator::Validate(static_cast<uint32_t>(vertexStride), this->elements);
		}

		//The number of bytes from one vertex to the next.
		constexpr size_t VertexStride() const noexcept { return vertexStride; }

		//Gets the vertex shader declaration.
		const std::vector<VertexElement>& GetVertexElements() const {
			return elements;
		}

	private:
		std::vector<VertexElement> elements;
		size_t vertexStride{ 0 };
	};

	// Concept C++20 que substitui a interface IVertexType do XNA em tempo de compilacao
	template<typename T>
	concept VertexType = requires {
		{ T::GetVertexDeclaration() } -> std::convertible_to<const Xna::VertexDeclaration&>;
	};

	// VertexPositionColor (16 bytes)
	// Describes a custom vertex format structure that contains position and color information.
	struct VertexPositionColor {
		Vector3 Position{};
		Xna::Color Color{};

		static const Xna::VertexDeclaration& GetVertexDeclaration() {
			static const Xna::VertexDeclaration declaration({
				VertexElement(offsetof(VertexPositionColor, Position), VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
				VertexElement(offsetof(VertexPositionColor, Color),    VertexElementFormat::Color,   VertexElementUsage::Color,    0)
				});
			return declaration;
		}

		// Mantido para compatibilidade sintatica com XNA/C#
		static const inline Xna::VertexDeclaration& VertexDeclaration = GetVertexDeclaration();

		constexpr VertexPositionColor() noexcept = default;

		constexpr VertexPositionColor(Vector3 const& position, Xna::Color const& color) noexcept
			: Position(position), Color(color) {}

		constexpr bool operator==(const VertexPositionColor& other) const noexcept = default;
	};

	static_assert(sizeof(VertexPositionColor) == 16, "VertexPositionColor deve ter exatamente 16 bytes (sem padding).");

	// VertexPositionColorTexture (24 bytes)
	// Describes a custom vertex format structure that contains position, color, and one set of texture coordinates.
	struct VertexPositionColorTexture {
		Vector3 Position{};
		Xna::Color Color{};
		Vector2 TextureCoordinate{};

		static const Xna::VertexDeclaration& GetVertexDeclaration() {
			static const Xna::VertexDeclaration declaration({
				VertexElement(offsetof(VertexPositionColorTexture, Position),          VertexElementFormat::Vector3, VertexElementUsage::Position,          0),
				VertexElement(offsetof(VertexPositionColorTexture, Color),             VertexElementFormat::Color,   VertexElementUsage::Color,             0),
				VertexElement(offsetof(VertexPositionColorTexture, TextureCoordinate), VertexElementFormat::Vector2, VertexElementUsage::TextureCoordinate, 0)
				});
			return declaration;
		}

		static const inline Xna::VertexDeclaration& VertexDeclaration = GetVertexDeclaration();

		constexpr VertexPositionColorTexture() noexcept = default;

		constexpr VertexPositionColorTexture(Vector3 const& position, Xna::Color const& color, Vector2 const& textureCoordinate) noexcept
			: Position(position), Color(color), TextureCoordinate(textureCoordinate) {}

		constexpr bool operator==(const VertexPositionColorTexture& other) const noexcept = default;
	};

	static_assert(sizeof(VertexPositionColorTexture) == 24, "VertexPositionColorTexture deve ter exatamente 24 bytes (sem padding).");

	// VertexPositionNormalTexture (32 bytes)
	// Describes a custom vertex format structure that contains position, normal data, and one set of texture coordinates.
	struct VertexPositionNormalTexture {
		Vector3 Position{};
		Vector3 Normal{};
		Vector2 TextureCoordinate{};

		static const Xna::VertexDeclaration& GetVertexDeclaration() {
			static const Xna::VertexDeclaration declaration({
				VertexElement(offsetof(VertexPositionNormalTexture, Position),          VertexElementFormat::Vector3, VertexElementUsage::Position,          0),
				VertexElement(offsetof(VertexPositionNormalTexture, Normal),            VertexElementFormat::Vector3, VertexElementUsage::Normal,            0),
				VertexElement(offsetof(VertexPositionNormalTexture, TextureCoordinate), VertexElementFormat::Vector2, VertexElementUsage::TextureCoordinate, 0)
				});
			return declaration;
		}

		static const inline Xna::VertexDeclaration& VertexDeclaration = GetVertexDeclaration();

		constexpr VertexPositionNormalTexture() noexcept = default;

		constexpr VertexPositionNormalTexture(Vector3 const& position, Vector3 const& normal, Vector2 const& textureCoordinate) noexcept
			: Position(position), Normal(normal), TextureCoordinate(textureCoordinate) {}

		constexpr bool operator==(const VertexPositionNormalTexture& other) const noexcept = default;
	};

	static_assert(sizeof(VertexPositionNormalTexture) == 32, "VertexPositionNormalTexture deve ter exatamente 32 bytes (sem padding).");

	// VertexPositionTexture (20 bytes)
	// Describes a custom vertex format structure that contains position and one set of texture coordinates.
	struct VertexPositionTexture {
		Vector3 Position{};
		Vector2 TextureCoordinate{};

		static const Xna::VertexDeclaration& GetVertexDeclaration() {
			static const Xna::VertexDeclaration declaration({
				VertexElement(offsetof(VertexPositionTexture, Position),          VertexElementFormat::Vector3, VertexElementUsage::Position,          0),
				VertexElement(offsetof(VertexPositionTexture, TextureCoordinate), VertexElementFormat::Vector2, VertexElementUsage::TextureCoordinate, 0)
				});
			return declaration;
		}

		static const inline Xna::VertexDeclaration& VertexDeclaration = GetVertexDeclaration();

		constexpr VertexPositionTexture() noexcept = default;

		constexpr VertexPositionTexture(Vector3 const& position, Vector2 const& textureCoordinate) noexcept
			: Position(position), TextureCoordinate(textureCoordinate) {}

		constexpr bool operator==(const VertexPositionTexture& other) const noexcept = default;
	};

	static_assert(sizeof(VertexPositionTexture) == 20, "VertexPositionTexture deve ter exatamente 20 bytes (sem padding).");

	struct VertexPositionColorNormalTexture {
		Vector3 Position;
		Xna::Color Color;
		Vector3 Normal;
		Vector2 TextureCoordinate;

		static const Xna::VertexDeclaration& GetVertexDeclaration() {
			static const Xna::VertexDeclaration declaration({
					VertexElement(offsetof(VertexPositionColorNormalTexture, Position), VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
					VertexElement(offsetof(VertexPositionColorNormalTexture, Color), VertexElementFormat::Color, VertexElementUsage::Color, 0),
					VertexElement(offsetof(VertexPositionColorNormalTexture, Normal), VertexElementFormat::Vector3, VertexElementUsage::Normal, 0),
					VertexElement(offsetof(VertexPositionColorNormalTexture, TextureCoordinate), VertexElementFormat::Vector2, VertexElementUsage::TextureCoordinate, 0)
				});
			return declaration;
		}

		static inline const Xna::VertexDeclaration VertexDeclaration = GetVertexDeclaration();

		constexpr VertexPositionColorNormalTexture() noexcept = default;

		constexpr VertexPositionColorNormalTexture(
			Vector3 position, Xna::Color color, Vector3 normal, Vector2 texCoordinate) noexcept
			: Position(position), Color(color), Normal(normal), TextureCoordinate(texCoordinate) {}

		constexpr bool operator==(const VertexPositionColorNormalTexture& other) const noexcept = default;
	};

	static_assert(sizeof(VertexPositionColorNormalTexture) == 36, "VertexPositionColorNormalTexture deve ter exatamente 36 bytes (sem padding).");

	//Represents a list of 3D vertices to be streamed to the graphics device.
	class XNPP_API VertexBuffer {
	public:
		VertexBuffer() = default;

		VertexBuffer(const Xna::GraphicsDevice& graphicsDevice, const Xna::VertexDeclaration& vertexDeclaration, size_t vertexCount, Xna::BufferUsage usage = Xna::BufferUsage::WriteOnly)
			: VertexBuffer(graphicsDevice, vertexDeclaration, vertexCount, usage, false) {}

		virtual ~VertexBuffer() = default;

		void Dispose() {
			m_impl.reset();
		}

		bool IsDisposed() const { return m_impl == nullptr; }

		Xna::BufferUsage BufferUsage() const;
		size_t VertexCount() const;
		const Xna::VertexDeclaration& VertexDeclaration() const;

		void Bind(uint8_t stream, uint32_t startVertex, uint32_t numVertices) const;

		template<typename T>
		void SetData(std::span<const T> data) {
			SetDataInternal(0, data.data(), 0, data.size(), VertexDeclaration().VertexStride(), SetDataOptions::None);
		}

		template<typename T>
		void SetData(size_t offsetInBytes, std::span<const T> data, size_t startIndex, size_t elementCount, size_t vertexStride) {
			SetDataInternal(offsetInBytes, data.data(), startIndex, elementCount, vertexStride, SetDataOptions::None);
		}

		template<typename T>
		void GetData(size_t offsetInBytes, std::span<T> data, size_t startIndex, size_t elementCount, size_t vertexStride) const {
			GetDataInternal(offsetInBytes, data.data(), startIndex, elementCount, vertexStride);
		}

		//Público para permitir poliformismo
		struct Impl;
		explicit VertexBuffer(std::shared_ptr<Impl> impl) : m_impl(std::move(impl)) {}

	protected:
		VertexBuffer(const Xna::GraphicsDevice& device, const Xna::VertexDeclaration& vertexDeclaration, size_t vertexCount, Xna::BufferUsage usage, bool isDynamic);

		void SetDataInternal(size_t offsetInBytes, const void* data, size_t startIndex, size_t elementCount, size_t vertexStride, SetDataOptions options);
		void GetDataInternal(size_t offsetInBytes, void* data, size_t startIndex, size_t elementCount, size_t vertexStride) const;

		std::shared_ptr<Impl> m_impl;
	};

	//Represents a list of 3D vertices to be streamed to the graphics device. 
	class DynamicVertexBuffer final : public VertexBuffer {
	public:
		DynamicVertexBuffer() = default;

		DynamicVertexBuffer(const GraphicsDevice& graphicsDevice, const Xna::VertexDeclaration& vertexDeclaration, size_t vertexCount, Xna::BufferUsage usage)
			: VertexBuffer(graphicsDevice, vertexDeclaration, vertexCount, usage, true) {}

		~DynamicVertexBuffer() override = default;

		template<typename T>
		void SetData(std::span<const T> data, SetDataOptions options = SetDataOptions::Discard) {
			SetDataInternal(0, data.data(), 0, data.size(), VertexDeclaration().VertexStride(), options);
		}

		template<typename T>
		void SetData(std::span<const T> data, size_t startIndex, size_t elementCount, SetDataOptions options) {
			SetDataInternal(0, data.data(), startIndex, elementCount, VertexDeclaration().VertexStride(), options);
		}

		template<typename T>
		void SetData(size_t offsetInBytes, std::span<const T> data, size_t startIndex, size_t elementCount, size_t vertexStride, SetDataOptions options) {
			SetDataInternal(offsetInBytes, data.data(), startIndex, elementCount, vertexStride, options);
		}
	};

	//Binding structure that specifies a vertex buffer and other per-vertex parameters (such as offset and instancing) for a graphics device.
	struct VertexBufferBinding {
		//Creates an instance of this object.
		constexpr VertexBufferBinding() = default;
		//Creates an instance of this object.
		VertexBufferBinding(Xna::VertexBuffer* vertexBuffer, uint32_t vertexOffset, uint32_t instanceFrequency)
			: vertexBuffer(vertexBuffer), vertexOffset(vertexOffset), instanceFrequency(instanceFrequency) {}
		//Creates an instance of this object.
		VertexBufferBinding(Xna::VertexBuffer* vertexBuffer, uint32_t vertexOffset)
			: VertexBufferBinding(vertexBuffer, vertexOffset, 0) {}
		//Creates an instance of this object.
		VertexBufferBinding(Xna::VertexBuffer* vertexBuffer) : vertexBuffer(vertexBuffer) {}

		//Gets the offset between the beginning of the buffer and the vertex data to use.
		Xna::VertexBuffer* VertexBuffer() const noexcept { return vertexBuffer; }
		//Gets a vertex buffer.
		size_t VertexOffset() const noexcept { return vertexOffset; }
		//Gets the instancing frequency.
		size_t InstanceFrequency() const noexcept { return instanceFrequency; }

	private:
		Xna::VertexBuffer* vertexBuffer{ nullptr };
		uint32_t vertexOffset{ 0 };
		uint32_t instanceFrequency{ 0 };
	};
}

//////////////////////////////////////////////////////////////////
// DISPLAY MODE													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Describes the display mode. 
	struct DisplayMode {
	public:
		constexpr DisplayMode() = default;
		constexpr DisplayMode(int32_t width, int32_t height, SurfaceFormat format) : Width(width), Height(height), Format(format) {}

		constexpr bool operator==(const DisplayMode& other) const noexcept = default;

		//Gets the aspect ratio used by the graphics device.
		constexpr float AspectRatio() const noexcept {
			if (Height == 0 || Width == 0)
				return 0;

			return static_cast<float>(Width) / static_cast<float>(Height);
		}

		//Returns the title safe area of the display.
		constexpr Rectangle TitleSafeArea() const { return { 0,0,Width, Height }; }

		int32_t Width{ 0 };
		int32_t Height{ 0 };
		SurfaceFormat Format{ SurfaceFormat::Unknown };
	};

	//Manipulates a collection of DisplayMode structures. 
	using DisplayModeCollection = std::vector<DisplayMode>;
}

//////////////////////////////////////////////////////////////////
// GRAPHICS ADAPTER												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct AdapterDescription {
		//Retrieves a string used for presentation to the user.
		std::string description;
		//Retrieves a value that is used to help identify a particular chip set. 
		uint32_t deviceId{ 0 };
		//Retrieves a string that contains the device name.
		std::string deviceName;
		//Determines if this instance of GraphicsAdapter is the default adapter.
		bool isDefaultAdapter{ false };
		//Retrieves the handle of the monitor
		intptr_t monitorHandle{ 0 };
		//Retrieves a value used to help identify the revision level of a particular chip set.
		uint32_t revision{ 0 };
		//Retrieves a value used to identify the subsystem.
		uint32_t subSystemId{ 0 };
		//Retrieves a value used to identify the manufacturer.
		uint32_t vendorId{ 0 };

		constexpr bool operator==(const AdapterDescription& other) const noexcept = default;
	};

	//Provides methods to retrieve and manipulate graphics adapters.
	class XNPP_API GraphicsAdapter {
	public:
		GraphicsAdapter() = default;

		//Collection of available adapters on the system.
		static std::vector<GraphicsAdapter*> Adapters();

		//Gets the current display mode.
		DisplayMode CurrentDisplayMode() const;
		//Gets the default adapter. 
		static GraphicsAdapter* DefaultAdapter();
		//Determines if the graphics adapter is in widescreen mode.
		bool IsWideScreen() const {
			return CurrentDisplayMode().AspectRatio() > 1.6000000238418579;
		}
		//Returns a collection of supported display modes for the current adapter.
		const DisplayModeCollection& SupportedDisplayModes() const;
		//Retrieves the adapter description.
		const AdapterDescription& Description() const;

		//Gets or sets a NULL device. 
		//bgfx: init.type = bgfx::RendererType::Noop;
		static inline bool UseNullDevice = false;
		//Gets or sets a NULL device. 
		//bgfx: init.vendorId = BGFX_PCI_ID_SOFTWARE_RASTERIZER;
		static inline bool UseReferenceDevice = false;

		const bool operator==(const GraphicsAdapter& other) const noexcept;

		struct Impl;
		explicit GraphicsAdapter(std::shared_ptr<Impl> impl) : m_impl(std::move(impl)) {}

	private:
		std::shared_ptr<Impl> m_impl;
	};
}

//////////////////////////////////////////////////////////////////
// PRESENTATION PARAMETERS										//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Defines flags that describe the relationship between the adapter refresh rate and the rate at which Present operations are completed. 
	enum class PresentationInterval {
		//Equivalent to setting One.
		Default,
		//The driver waits for the vertical retrace period (the runtime will beam trace to prevent tearing).
		//Present operations are not affected more frequently than the screen refresh rate; 
		//the runtime completes one Present operation per adapter refresh period, at most.
		//This option is always available for both windowed and full-screen swap chains.
		One,
		//The driver waits for the vertical retrace period.
		//Present operations are not affected more frequently than every second screen refresh. 
		Two,
		//The runtime updates the window client area immediately, and might do so more than once during the adapter refresh period.
		//Present operations might be affected immediately.
		//This option is always available for both windowed and full-screen swap chains.
		Immediate
	};

	//Contains presentation parameters. 
	struct PresentationParameters {
		//Gets or sets a value indicating the width of the new swap chain's back buffer.
		int32_t BackBufferWidth{ 0 };
		//Gets or sets a value indicating the height of the new swap chain's back buffer.
		int32_t BackBufferHeight{ 0 };
		//Gets or sets the format of the back buffer.
		SurfaceFormat BackBufferFormat{ SurfaceFormat::Color };
		//Gets or sets the handle to the device window. 
		intptr_t DeviceWindowHandle{ 0 };
		//Gets or sets the handle to the display window. 
		intptr_t DeviceDisplayHandle{ 0 };
		//Gets or sets a value indicating whether the application is in full screen mode.
		bool IsFullScreen{ false };
		//Gets or sets a value indicating the number of sample locations during multisampling.
		int32_t MultiSampleCount{ 0 };
		//Gets or sets the maximum rate at which the swap chain's back buffers can be presented to the front buffer.
		Xna::PresentationInterval PresentationInterval{ Xna::PresentationInterval::Default };
		//Gets or sets the depth stencil data format.
		DepthFormat DepthStencilFormat{ DepthFormat::None };
		//Obtém ou define se a plataforma Linux está sob o ambiente gráfico Wayland.
		bool IsWayland{ false };

		constexpr bool operator==(const PresentationParameters& other) const noexcept = default;
	};
}

//////////////////////////////////////////////////////////////////
// TEXTURE2D													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Represents a texture resource. 
	class Texture {
	public:
		virtual ~Texture() = default;

		//Gets the format of the texture data.
		virtual SurfaceFormat Format() const { return SurfaceFormat::Color; }
		//Gets the number of texture levels in a multilevel texture. 
		virtual int32_t LevelCount() const { return 0; }

	protected:
		Texture() = default;
	};

	//Represents a 2D grid of texels. 
	class XNPP_API Texture2D : public Texture {
	public:
		Texture2D() = default;
		//Creates a new instance of this object.
		Texture2D(GraphicsDevice& device, size_t width, size_t height, Xna::BufferUsage usage = BufferUsage::WriteOnly)
			: Texture2D(device, width, height, false, SurfaceFormat::Color, usage) {}
		//Creates a new instance of this object.
		Texture2D(GraphicsDevice& device, size_t width, size_t height, bool mipMap, SurfaceFormat format, Xna::BufferUsage usage = BufferUsage::WriteOnly);

		~Texture2D() override {}

		void Dispose() { impl.reset(); }
		bool IsDisposed() const { return impl == nullptr; }

		void Bind(uint8_t stage, uint16_t samplerHandle) const;
		Xna::BufferUsage BufferUsage() const;

		//Gets the format of the texture data.
		SurfaceFormat Format() const override;
		//Gets the number of texture levels in a multilevel texture. 
		int32_t LevelCount() const override;

		//Gets the size of this resource.
		Rectangle Bounds() const;
		//Gets the height of this texture resource, in pixels.
		size_t Height() const;
		//Gets the width of this texture resource, in pixels.
		size_t Width() const;

		//Gets a copy of 2D texture data.
		template <typename T>
		void GetData(std::span<T> data) { GetData(data, 0, data.size()); }

		//Gets a copy of 2D texture data, specifying a start index and number of elements.
		template <typename T>
		void GetData(std::span<T> data, size_t startIndex, size_t elementCount) {
			GetData(0, nullptr, data, startIndex, elementCount);
		}

		//Gets a copy of 2D texture data, specifying a mimap level, source rectangle, start index, and number of elements.
		template <typename T>
		void GetData(size_t level, const Rectangle* rect, std::span<T> data, size_t startIndex, size_t elementCount) {
			InternalGetData(level, rect, data.data(), startIndex, elementCount, sizeof(T));
		}

		//Sets data to the texture.
		template <typename T>
		void SetData(std::span<const T> data) {
			SetData(data, 0, data.size());
		}

		//Sets data to the texture.
		template <typename T>
		void SetData(std::span<const T> data, size_t startIndex, size_t elementCount) {
			SetData(0, nullptr, data, startIndex, elementCount);
		}

		//Sets 2D texture data, specifying a mipmap level, source rectangle, start index, and number of elements.
		template <typename T>
		void SetData(size_t level, const Rectangle* rect, std::span<const T> data, size_t startIndex, size_t elementCount) {
			InternalSetData(level, rect, data.data(), startIndex, elementCount, sizeof(T));
		}

		//Saves texture data as a .jpg.
		void SaveAsJpeg(Stream& stream, size_t width, size_t height);
		//Saves texture data as a .png.
		void SaveAsPng(Stream& stream, size_t width, size_t height);

		//Loads texture data from a stream. 
		static Texture2D FromStream(GraphicsDevice* device, Stream& stream) {
			return FromStream(device, stream, 0, 0, false);
		}

		//Loads texture data from a data. 
		static Texture2D FromStream(GraphicsDevice* device, Stream& stream, size_t width, size_t height, bool zoom);

		struct Impl;
		Texture2D(std::shared_ptr<Impl> impl) : impl(std::move(impl)) {}
		const std::shared_ptr<Impl>& GetImpl() const noexcept { return impl; }

	private:
		void InternalSetData(
			size_t level, const Rectangle* rect,
			const void* data,
			size_t startIndex,
			size_t elementCount,
			size_t dataElementSize);

		void InternalGetData(
			size_t level, const Rectangle* rect,
			void* data,
			size_t startIndex,
			size_t elementCount,
			size_t dataElementSize) const;

	protected:
		std::shared_ptr<Impl> impl;
	};
}

//////////////////////////////////////////////////////////////////
// TEXTURE3D													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	class XNPP_API Texture3D final : public Texture {
	public:
		Texture3D() = default;

		Texture3D(
			GraphicsDevice& graphicsDevice,
			size_t width,
			size_t height,
			size_t depth,
			bool mipMap,
			SurfaceFormat format,
			Xna::BufferUsage usage = BufferUsage::WriteOnly);

		~Texture3D() override = default;

		void Dispose() { m_impl.reset(); }
		bool IsDisposed() const { return m_impl == nullptr; }

		void Bind(uint8_t stage, uint16_t samplerHandle) const;
		Xna::BufferUsage BufferUsage() const;

		SurfaceFormat Format() const override;
		int32_t LevelCount() const override;

		size_t Depth() const;
		size_t Height() const;
		size_t Width() const;

		template <class T>
		void GetData(std::span<T> data) const {
			GetData<T>(data, 0, data.size());
		}

		template <class T>
		void GetData(std::span<T> data, size_t startIndex, size_t elementCount) const {
			GetData<T>(0, 0, 0, Width(), Height(), Depth(), data, startIndex, elementCount);
		}

		template <class T>
		void GetData(
			size_t level, size_t left, size_t top, size_t right,
			size_t bottom, size_t front, size_t back,
			std::span<T> data, size_t startIndex, size_t elementCount) const {
			InternalGetData(level, left, top, right, bottom, front, back, data.data(), startIndex, elementCount, sizeof(T));
		}

		template <class T>
		void SetData(std::span<const T> data) {
			SetData<T>(data, 0, data.size());
		}

		template <class T>
		void SetData(std::span<const T> data, size_t startIndex, size_t elementCount) {
			SetData<T>(0, 0, 0, Width(), Height(), Depth(), data, startIndex, elementCount);
		}

		template <class T>
		void SetData(
			size_t level, size_t left, size_t top, size_t right,
			size_t bottom, size_t front, size_t back,
			std::span<const T> data, size_t startIndex, size_t elementCount) {
			InternalSetData(level, left, top, right, bottom, front, back, data.data(), startIndex, elementCount, sizeof(T));
		}

		struct Impl;
		explicit Texture3D(std::shared_ptr<Impl> impl) : m_impl(std::move(impl)) {}

	private:
		void InternalSetData(
			size_t level, size_t left, size_t top, size_t right,
			size_t bottom, size_t front, size_t back,
			const void* data, size_t startIndex,
			size_t elementCount, size_t dataElementSize);

		void InternalGetData(
			size_t level, size_t left, size_t top, size_t right,
			size_t bottom, size_t front, size_t back,
			void* data, size_t startIndex,
			size_t elementCount, size_t dataElementSize) const;

		std::shared_ptr<Impl> m_impl;
	};
}

//////////////////////////////////////////////////////////////////
// TEXTURE CUBE													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Defines the faces of a cube map in the TextureCube class type.
	enum class CubeMapFace {
		//Positive x-face of the cube map.
		PositiveX = 0,
		//Negative x-face of the cube map.
		NegativeX = 1,
		//Positive y-face of the cube map.
		PositiveY = 2,
		//Negative y-face of the cube map.
		NegativeY = 3,
		//Positive z-face of the cube map.
		PositiveZ = 4,
		//Negative z-face of the cube map.
		NegativeZ = 5
	};

	// Represents a set of six 2D textures, one for each face of a cube.
	class XNPP_API TextureCube : public Texture {
	public:
		TextureCube() = default;

		TextureCube(
			GraphicsDevice& graphicsDevice,
			size_t size,
			bool mipMap,
			SurfaceFormat format,
			Xna::BufferUsage usage = BufferUsage::WriteOnly);

		~TextureCube() override = default;

		void Dispose() { m_impl.reset(); }
		bool IsDisposed() const { return m_impl == nullptr; }

		void Bind(uint8_t stage, uint16_t samplerHandle) const;
		Xna::BufferUsage BufferUsage() const;

		// Gets the format of the texture data.
		SurfaceFormat Format() const override;
		// Gets the number of texture levels in a multilevel texture.
		int32_t LevelCount() const override;
		// Gets the width and height of this texture resource, in pixels.
		size_t Size() const;

		// Gets a copy of cube texture data.
		template <typename T>
		void GetData(CubeMapFace cubeMapFace, std::span<T> data) const {
			GetData<T>(cubeMapFace, data, 0, data.size());
		}

		// Gets a copy of cube texture data, specifying a start index and number of elements.
		template <typename T>
		void GetData(CubeMapFace cubeMapFace, std::span<T> data, size_t startIndex, size_t elementCount) const {
			GetData<T>(cubeMapFace, 0, nullptr, data, startIndex, elementCount);
		}

		// Gets a copy of cube texture data, specifying a mipmap level, source rectangle, start index, and number of elements.
		template <typename T>
		void GetData(CubeMapFace cubeMapFace, size_t level, const Rectangle* rect, std::span<T> data, size_t startIndex, size_t elementCount) const {
			InternalGetData(cubeMapFace, level, rect, data.data(), startIndex, elementCount, sizeof(T));
		}

		// Sets cube texture data.
		template <typename T>
		void SetData(CubeMapFace cubeMapFace, std::span<const T> data) {
			SetData<T>(cubeMapFace, data, 0, data.size());
		}

		// Sets cube texture data, specifying a start index and number of elements.
		template <typename T>
		void SetData(CubeMapFace cubeMapFace, std::span<const T> data, size_t startIndex, size_t elementCount) {
			SetData<T>(cubeMapFace, 0, nullptr, data, startIndex, elementCount);
		}

		// Sets cube texture data, specifying a mipmap level, source rectangle, start index, and number of elements.
		template <typename T>
		void SetData(CubeMapFace cubeMapFace, size_t level, const Rectangle* rect, std::span<const T> data, size_t startIndex, size_t elementCount) {
			InternalSetData(cubeMapFace, level, rect, data.data(), startIndex, elementCount, sizeof(T));
		}

		struct Impl;
		explicit TextureCube(std::shared_ptr<Impl> impl) : m_impl(std::move(impl)) {}

	private:
		void InternalSetData(
			CubeMapFace cubeMapFace,
			size_t level, const Rectangle* rect,
			const void* data, size_t startIndex,
			size_t elementCount, size_t dataElementSize);

		void InternalGetData(
			CubeMapFace cubeMapFace,
			size_t level, const Rectangle* rect,
			void* data, size_t startIndex,
			size_t elementCount, size_t dataElementSize) const;

	protected:
		std::shared_ptr<Impl> m_impl;
	};
}

//////////////////////////////////////////////////////////////////
// RENDERTARGET 2D												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	enum class RenderTargetUsage
	{
		DiscardContents,
		PreserveContents,
		PlatformContents,
	};

	enum class MultiSampleType {
		None = 0,
		NonMaskable = 1,
		TwoSamples = 2,
		FourSamples = 4,
		EightSamples = 8,
		SixteenSamples = 16
	};

	class XNPP_API RenderTarget2D final : public Texture2D {
	public:
		RenderTarget2D() = default;

		// Construtor padrão estilo XNA 4.0 / MonoGame
		RenderTarget2D(
			GraphicsDevice& graphicsDevice,
			size_t width,
			size_t height,
			bool mipMap = false,
			SurfaceFormat preferredFormat = SurfaceFormat::Color,
			DepthFormat preferredDepthFormat = DepthFormat::None,
			int32_t preferredMultiSampleCount = 0,
			Xna::RenderTargetUsage usage = RenderTargetUsage::DiscardContents,
			Xna::BufferUsage bufferUsage = BufferUsage::WriteOnly);

		// Sobrecarga compatível com XNA 3.1 (numberLevels + BufferUsage)
		RenderTarget2D(
			GraphicsDevice& graphicsDevice,
			size_t width,
			size_t height,
			int32_t numberLevels,
			SurfaceFormat format,
			Xna::BufferUsage usage = BufferUsage::WriteOnly)
			: RenderTarget2D(
				graphicsDevice, width, height,
				numberLevels > 1, format,
				DepthFormat::None, 0,
				RenderTargetUsage::DiscardContents, usage) {}

		// Sobrecarga compatível com XNA 3.1 (MultiSampleType + multiSampleQuality)
		RenderTarget2D(
			GraphicsDevice& graphicsDevice,
			size_t width,
			size_t height,
			int32_t numberLevels,
			SurfaceFormat format,
			MultiSampleType multiSampleType,
			int32_t /*multiSampleQuality*/,
			Xna::BufferUsage usage = BufferUsage::WriteOnly)
			: RenderTarget2D(
				graphicsDevice, width, height,
				numberLevels > 1, format,
				DepthFormat::None, static_cast<int32_t>(multiSampleType),
				RenderTargetUsage::DiscardContents, usage) {}

		~RenderTarget2D() override = default;

		// Propriedades específicas de RenderTarget2D
		DepthFormat DepthStencilFormat() const;
		int32_t MultiSampleCount() const;
		Xna::RenderTargetUsage RenderTargetUsage() const;
		void RenderTargetUsage(Xna::RenderTargetUsage usage);

		// Helper para vincular este RenderTarget em uma View do bgfx
		void BindAsTarget(uint16_t viewId) const;

		struct Impl;
	};
}

//////////////////////////////////////////////////////////////////
// RENDER TARGET CUBE											//
//////////////////////////////////////////////////////////////////
namespace Xna {
	class XNPP_API RenderTargetCube final : public TextureCube {
	public:
		RenderTargetCube() = default;

		// Construtor padrão estilo XNA 4.0 / MonoGame
		RenderTargetCube(
			GraphicsDevice& graphicsDevice,
			size_t size,
			bool mipMap = false,
			SurfaceFormat preferredFormat = SurfaceFormat::Color,
			DepthFormat preferredDepthFormat = DepthFormat::None,
			int32_t preferredMultiSampleCount = 0,
			Xna::RenderTargetUsage usage = RenderTargetUsage::DiscardContents,
			Xna::BufferUsage bufferUsage = BufferUsage::WriteOnly);

		// Sobrecarga compatível com XNA 3.1 (numberLevels)
		RenderTargetCube(
			GraphicsDevice& graphicsDevice,
			size_t size,
			int32_t numberLevels,
			SurfaceFormat format,
			Xna::BufferUsage usage = BufferUsage::WriteOnly)
			: RenderTargetCube(
				graphicsDevice, size,
				numberLevels > 1, format,
				DepthFormat::None, 0,
				RenderTargetUsage::DiscardContents, usage) {}

		// Sobrecarga compatível com XNA 3.1 (MultiSampleType + multiSampleQuality)
		RenderTargetCube(
			GraphicsDevice& graphicsDevice,
			size_t size,
			int32_t numberLevels,
			SurfaceFormat format,
			MultiSampleType multiSampleType,
			int32_t /*multiSampleQuality*/,
			Xna::BufferUsage usage = BufferUsage::WriteOnly)
			: RenderTargetCube(
				graphicsDevice, size,
				numberLevels > 1, format,
				DepthFormat::None, static_cast<int32_t>(multiSampleType),
				RenderTargetUsage::DiscardContents, usage) {}

		~RenderTargetCube() override = default;

		// Propriedades específicas de RenderTargetCube
		DepthFormat DepthStencilFormat() const;
		int32_t MultiSampleCount() const;
		Xna::RenderTargetUsage RenderTargetUsage() const;
		void RenderTargetUsage(Xna::RenderTargetUsage usage);

		// Helper para vincular uma face específica do Cubemap em uma View do bgfx
		void BindAsTarget(uint16_t viewId, CubeMapFace face) const;

		struct Impl;
	};
}

//////////////////////////////////////////////////////////////////
// EFFECT                                                       //
//////////////////////////////////////////////////////////////////
namespace Xna {
	enum class EffectParameterClass {
		Scalar,
		Vector,
		Matrix,
		Object,
		Struct
	};

	enum class EffectParameterType {
		Void,
		Bool,
		Int32,
		Single,
		String,
		Texture,
		Texture1D,
		Texture2D,
		Texture3D,
		TextureCube
	};

	class XNPP_API EffectParameter {
	public:
		EffectParameter() = default;

		const std::string& Name() const;
		EffectParameterClass ParameterClass() const;
		EffectParameterType ParameterType() const;
		size_t RowCount() const;
		size_t ColumnCount() const;

		// Setters
		void SetValue(bool value);
		void SetValue(int32_t value);
		void SetValue(float value);
		void SetValue(Vector2 const& value);
		void SetValue(Vector3 const& value);
		void SetValue(Vector4 const& value);
		void SetValue(Matrix const& value);
		void SetValue(std::span<const Matrix> value);
		void SetValue(Texture2D const& value);
		void SetValue(Texture3D const& value);
		void SetValue(TextureCube const& value);

		// Getters
		bool GetValueBoolean() const;
		int32_t GetValueInt32() const;
		float GetValueSingle() const;
		Vector2 GetValueVector2() const;
		Vector3 GetValueVector3() const;
		Vector4 GetValueVector4() const;
		Matrix GetValueMatrix() const;
		Texture2D GetValueTexture2D() const;

		struct Impl;
		explicit EffectParameter(std::shared_ptr<Impl> impl) : m_impl(std::move(impl)) {}
		const std::shared_ptr<Impl>& GetImpl() const noexcept { return m_impl; }

	private:
		std::shared_ptr<Impl> m_impl;
	};

	class XNPP_API EffectParameterCollection {
	public:
		EffectParameterCollection() = default;
		explicit EffectParameterCollection(std::vector<EffectParameter> parameters);

		size_t Count() const noexcept { return m_parameters.size(); }
		const EffectParameter& operator[](size_t index) const { return m_parameters[index]; }
		const EffectParameter* operator[](std::string_view name) const;

		auto begin() const noexcept { return m_parameters.begin(); }
		auto end() const noexcept { return m_parameters.end(); }

	private:
		std::vector<EffectParameter> m_parameters;
	};

	class XNPP_API EffectPass {
	public:
		EffectPass() = default;

		const std::string& Name() const;
		void Apply() const;

		struct Impl;
		explicit EffectPass(std::shared_ptr<Impl> impl) : m_impl(std::move(impl)) {}

	private:
		std::shared_ptr<Impl> m_impl;
	};

	class XNPP_API EffectPassCollection {
	public:
		EffectPassCollection() = default;
		explicit EffectPassCollection(std::vector<EffectPass> passes) : m_passes(std::move(passes)) {}

		size_t Count() const noexcept { return m_passes.size(); }
		const EffectPass& operator[](size_t index) const { return m_passes[index]; }
		const EffectPass* operator[](std::string_view name) const;

		auto begin() const noexcept { return m_passes.begin(); }
		auto end() const noexcept { return m_passes.end(); }

	private:
		std::vector<EffectPass> m_passes;
	};

	class XNPP_API EffectTechnique {
	public:
		EffectTechnique() = default;

		const std::string& Name() const;
		const EffectPassCollection& Passes() const;

		struct Impl;
		explicit EffectTechnique(std::shared_ptr<Impl> impl) : m_impl(std::move(impl)) {}

	private:
		std::shared_ptr<Impl> m_impl;
	};

	class XNPP_API EffectTechniqueCollection {
	public:
		EffectTechniqueCollection() = default;
		explicit EffectTechniqueCollection(std::vector<EffectTechnique> techniques) : m_techniques(std::move(techniques)) {}

		size_t Count() const noexcept { return m_techniques.size(); }
		const EffectTechnique& operator[](size_t index) const { return m_techniques[index]; }
		const EffectTechnique* operator[](std::string_view name) const;

		auto begin() const noexcept { return m_techniques.begin(); }
		auto end() const noexcept { return m_techniques.end(); }

	private:
		std::vector<EffectTechnique> m_techniques;
	};

	class XNPP_API Effect {
	public:
		Effect() = default;

		// No XNA original recebe byte[] compilado; no bgfx recebemos os binários VS e FS compilados pelo shaderc
		Effect(
			GraphicsDevice& graphicsDevice,
			std::span<const uint8_t> vertexShaderCode,
			std::span<const uint8_t> fragmentShaderCode);

		virtual ~Effect() = default;

		void Dispose() { m_impl.reset(); }
		bool IsDisposed() const noexcept { return m_impl == nullptr; }

		const EffectParameterCollection& Parameters() const;
		const EffectTechniqueCollection& Techniques() const;

		const EffectTechnique& CurrentTechnique() const;
		void CurrentTechnique(EffectTechnique const& technique);

		struct Impl;
		explicit Effect(std::shared_ptr<Impl> impl) : m_impl(std::move(impl)) {}

		Impl* GetImpl() const noexcept { return m_impl.get(); }
		const std::shared_ptr<Impl>& GetSharedImpl() const noexcept { return m_impl; }

	protected:
		Effect(
			std::shared_ptr<Impl> impl,
			GraphicsDevice& graphicsDevice,
			std::span<const uint8_t> vertexShaderCode,
			std::span<const uint8_t> fragmentShaderCode);

		virtual void OnApply() {}
		std::shared_ptr<Impl> m_impl;
	};
}

//////////////////////////////////////////////////////////////////
// SPRITE BATCH													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	class SpriteFont;

	enum class SpriteEffects
	{
		None = 1 << 0,
		FlipHorizontally = 1 << 1,
		FlipVertically = 1 << 2,
		Both = (int)FlipHorizontally | (int)FlipVertically,
	};

	//Defines sprite sort-rendering options.
	enum class SpriteSortMode
	{
		//Sprites are not drawn until End is called. End will apply graphics device settings and draw all the sprites in one batch, in the same order calls to Draw were received.
		//This mode allows Draw calls to two or more instances of SpriteBatch without introducing conflicting graphics device settings.
		//SpriteBatch defaults to Deferred mode.
		Deferred,
		//Begin will apply new graphics device settings, and sprites will be drawn within each Draw call.
		//In Immediate mode there can only be one active SpriteBatch instance without introducing conflicting device settings.
		Immediate,
		//Same as Deferred mode, except sprites are sorted by texture prior to drawing.
		//This can improve performance when drawing non-overlapping sprites of uniform depth.
		Texture,
		//Same as Deferred mode, except sprites are sorted by depth in back-to-front order prior to drawing. 
		//This procedure is recommended when drawing transparent sprites of varying depths.
		BackToFront,
		//Same as Deferred mode, except sprites are sorted by depth in front-to-back order prior to drawing.
		//This procedure is recommended when drawing opaque sprites of varying depths.
		FrontToBack,
	};

	//Enables a group of sprites to be drawn using the same settings.
	class XNPP_API SpriteBatch {
	public:
		SpriteBatch() = default;

		//Initializes a new instance of the class, which enables a group of sprites to be drawn using the same settings.
		SpriteBatch(GraphicsDevice& graphicsDevice);

		//Begins a sprite batch operation using the specified sort, blend, sampler, depth stencil, rasterizer state objects, plus a custom effect and a 2D transformation matrix.
		//Passing null for any of the state objects selects the default default state objects (BlendState.AlphaBlend, DepthStencilState.None, RasterizerState.CullCounterClockwise, SamplerState.LinearClamp). 
		//Passing a null effect selects the default SpriteBatch Class shader.
		void Begin(
			SpriteSortMode sortMode = SpriteSortMode::Deferred,
			const BlendState* blendState = nullptr,
			const SamplerState* samplerState = nullptr,
			const DepthStencilState* depthStencilState = nullptr,
			const RasterizerState* rasterizerState = nullptr,
			const Effect* effect = nullptr,
			const Matrix* transformMatrix = nullptr); //Matrix::Identity()		

		//Adds a sprite to a batch of sprites for rendering using the specified texture, position, source rectangle, color, rotation, origin, scale, effects and layer.
		void Draw(
			Texture2D const& texture,
			Vector2 position,
			Color color,
			const Rectangle* sourceRectangle = nullptr,
			float rotationInRadians = 0,
			Vector2 origin = Vector2::Zero(),
			Vector2 scale = Vector2::One(),
			SpriteEffects effects = SpriteEffects::None,
			float layerDepth = 0);

		//Adds a string to a batch of sprites for rendering using the specified font, text, position, color, rotation, origin, scale, effects and layer.
		void DrawString(
			SpriteFont const& spriteFont,
			std::string_view text,
			Vector2 position,
			Color color,
			float rotationInRadians = 0,
			Vector2 origin = Vector2::Zero(),
			Vector2 scale = Vector2::One(),
			SpriteEffects effects = SpriteEffects::None,
			float layerDepth = 0);

		//Adds a string to a batch of sprites for rendering using the specified font, text, position, color, rotation, origin, scale, effects and layer.
		void DrawString(
			SpriteFont const& spriteFont,
			std::u32string_view text,
			Vector2 position,
			Color color,
			float rotationInRadians = 0,
			Vector2 origin = Vector2::Zero(),
			Vector2 scale = Vector2::One(),
			SpriteEffects effects = SpriteEffects::None,
			float layerDepth = 0);

		//Flushes the sprite batch and restores the device state to how it was before Begin was called.
		void End();

		struct Impl;
		SpriteBatch(std::shared_ptr<Impl> impl) : m_impl(std::move(impl)) {}

	private:
		std::shared_ptr<Impl> m_impl;
	};
}

//////////////////////////////////////////////////////////////////
// SPRITE FONT													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Represents a font texture.
	class XNPP_API SpriteFont {
	public:
		SpriteFont() = default;

		SpriteFont(
			Texture2D texture,
			std::vector<Rectangle> glyphs,
			std::vector<Rectangle> cropping,
			std::vector<char32_t> charMap,
			float lineSpacing,
			float spacing,
			std::vector<Vector3> kerning,
			std::optional<char32_t> defaultCharacter)
			: textureValue(std::move(texture)), glyphData(std::move(glyphs)), croppingData(std::move(cropping)),
			characterMap(charMap), lineSpacing(lineSpacing), spacing(spacing),
			kerning(std::move(kerning)), defaultCharacter(defaultCharacter) {}

		// Returns the width and height of a string.
		Vector2 MeasureString(std::string_view text) const {
			return InternalMeasure(text);
		}

		// Returns the width and height of a string.
		Vector2 MeasureString(std::u32string_view text) const {
			return InternalMeasure(text);
		}

		//Gets or sets the default character for the font.
		std::optional<char32_t> DefaultCharacter() const noexcept {
			return defaultCharacter;
		}

		//Gets or sets the default character for the font.
		constexpr void DefaultCharacter(std::optional<char32_t> value) noexcept {
			defaultCharacter = value;
		}

		//Gets or sets the vertical distance (in pixels) between the base lines of two consecutive lines of text
		constexpr float LineSpacing() const noexcept {
			return lineSpacing;
		}

		//Gets or sets the vertical distance (in pixels) between the base lines of two consecutive lines of text
		void LineSpacing(float value) noexcept {
			lineSpacing = value;
		}

		//Gets or sets the spacing of the font characters.
		float Spacing() const noexcept {
			return spacing;
		}

		//Gets or sets the spacing of the font characters.
		void Spacing(float value) noexcept {
			spacing = value;
		}

		std::span<const char32_t> Characters() const {
			return characterMap;
		}

		std::span<const Rectangle> GlyphData() const {
			return glyphData;
		}

		std::span<const Rectangle> CroppingData() const {
			return croppingData;
		}

		std::span<const Vector3> Kerning() const {
			return kerning;
		}

		const Texture2D& Texture() const {
			return textureValue;
		}

		size_t GetIndexForCharacter(char32_t character) const;

	private:
		template <typename T>
		Vector2 InternalMeasure(T text) const {
			if (text.size() == 0)
				return {};

			Vector2 zero(0, lineSpacing);

			auto val2 = 0.0f;
			auto num = 0;
			auto val1 = 0.0f;
			auto flag = true;

			for (size_t index = 0; index < text.size(); ++index) {
				if (text[index] != '\r') {
					if (text[index] == '\n') {
						zero.X += std::max(val1, 0.0f);
						val1 = 0.0f;
						val2 = std::max(zero.X, val2);
						zero.Y = lineSpacing;
						flag = true;
						++num;
					}
					else
					{
						auto charIndex = GetIndexForCharacter(text[index]);
						Vector3 vector3 = kerning[charIndex];
						if (flag)
							vector3.X = std::max(vector3.X, 0.0f);
						else
							zero.X += spacing + val1;

						zero.X += vector3.X + vector3.Y;
						val1 = vector3.Z;

						charIndex = GetIndexForCharacter(text[index]);
						const auto& rectangle = croppingData[charIndex];
						zero.Y = std::max(zero.Y, static_cast<float>(rectangle.Height));
						flag = false;
					}
				}
			}

			zero.X += std::max(val1, 0.0f);
			zero.Y += num * lineSpacing;
			zero.X = std::max(zero.X, val2);
			return zero;
		}

	private:
		float lineSpacing{ 0 };
		float spacing{ 0 };
		std::optional<char32_t> defaultCharacter;
		Xna::Texture2D textureValue;
		std::vector<Rectangle> glyphData;
		std::vector<Rectangle> croppingData;
		std::vector<char32_t> characterMap;
		std::vector<Vector3> kerning;
	};
}

//////////////////////////////////////////////////////////////////
// GRAPHICS DEVICE SERVICE										//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Defines a mechanism for retrieving GraphicsDevice objects.
	struct IGraphicsDeviceService {
	public:
		virtual ~IGraphicsDeviceService() = default;

		//Retrieves a graphics device.
		virtual Xna::GraphicsDevice* GraphicsDevice() = 0;
		//The event that occurs when a graphics device is created.
		virtual IEvent<EventArgs>& DeviceCreated() = 0;
		//The event that occurs when a graphics device is reset.
		virtual IEvent<EventArgs>& DeviceReset() = 0;
	};
}

//////////////////////////////////////////////////////////////////
// GRAPHICS DEVICE												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Defines how vertex data is ordered.
	enum class PrimitiveType {
		//The data is ordered as a sequence of triangles; each triangle is described by three new vertices.
		//Back-face culling is affected by the current winding-order render state.
		TriangleList,
		//The data is ordered as a sequence of triangles; each triangle is described by two new vertices and one vertex from the previous triangle. 
		//The back-face culling flag is flipped automatically on even-numbered triangles.
		TriangleStrip,
		//The data is ordered as a sequence of line segments; each line segment is described by two new vertices.
		//The count may be any positive integer
		LineList,
		//The data is ordered as a sequence of line segments; each line segment is described by one new vertex and the last vertex from the previous line segment.
		//The count may be any positive integer.
		LineStrip,
	};

	//Specifies the buffer to use when calling Clear.
	enum class ClearOptions {
		Target = 1 << 0,
		DepthBuffer = 1 << 1,
		Stencil = 1 << 2,
	};

	constexpr ClearOptions operator|(ClearOptions lhs, ClearOptions rhs) noexcept {
		return static_cast<ClearOptions>(
			static_cast<uint32_t>(lhs) | static_cast<uint32_t>(rhs));
	}

	constexpr bool HasFlag(ClearOptions value, ClearOptions flag) noexcept {
		return (static_cast<uint32_t>(value) & static_cast<uint32_t>(flag)) != 0;
	}

	//Performs primitive-based rendering, creates resources, handles system-level variables, and creates shaders.
	class XNPP_API GraphicsDevice final {
	public:
		GraphicsDevice() = default;

		void Dispose() {
			m_impl = nullptr;
		}

		bool IsDisposed() const {
			return m_impl == nullptr;
		}

		// Creates an instance of this object.
		GraphicsDevice(::Xna::PresentationParameters const& presentationParameters);

		// Gets or sets a system-defined instance of a blend state object initialized for alpha blending.
		// The default value is BlendState.Opaque. 
		const ::Xna::BlendState& BlendState() const;

		// Gets or sets a system-defined instance of a blend state object initialized for alpha blending.
		// The default value is BlendState.Opaque. 
		void BlendState(Xna::BlendState const& value);

		// Gets or sets the color used for a constant-blend factor during alpha blending. 
		// The default value is White.
		Color BlendFactor() const;

		// Gets or sets the color used for a constant-blend factor during alpha blending.
		// The default value is White.
		void BlendFactor(Color const& color);

		// Gets or sets a system-defined instance of a depth-stencil state object.
		// The default value is DepthStencilState.Default.
		const ::Xna::DepthStencilState& DepthStencilState() const;

		// Gets or sets a system-defined instance of a depth-stencil state object.
		// The default value is DepthStencilState.Default.
		void DepthStencilState(::Xna::DepthStencilState const& value);

		// Gets or sets a bitmask controlling modification of the samples in a multisample render target.		
		int32_t MultiSampleMask() const;

		// Gets or sets a bitmask controlling modification of the samples in a multisample render target.		
		void MultiSampleMask(int32_t value);

		// Gets the presentation parameters associated with this graphics device.
		const ::Xna::PresentationParameters& PresentationParameters() const;

		// Gets or sets rasterizer state. 
		// The default value is RasterizerState.CullCounterClockwise.
		const ::Xna::RasterizerState& RasterizerState() const;

		// Gets or sets rasterizer state. 
		// The default value is RasterizerState.CullCounterClockwise.
		void RasterizerState(::Xna::RasterizerState const& value);

		// Gets or sets a reference value for stencil testing.
		// The default value is zero.
		int32_t ReferenceStencil() const;

		// Gets or sets a reference value for stencil testing.
		// The default value is zero.
		void ReferenceStencil(int32_t value);

		//Retrieves a collection of SamplerState objects for the current GraphicsDevice. 
		SamplerStateCollection& SamplerStates() const;

		//Gets or sets a viewport identifying the portion of the render target to receive draw calls. 
		::Xna::Viewport Viewport() const;

		//Gets or sets a viewport identifying the portion of the render target to receive draw calls. 
		void Viewport(::Xna::Viewport const& viewport);

		//Clears resource buffers. 
		void Clear(Color const& color);
		//Clears resource buffers. 
		void Clear(ClearOptions options, Color const& color, float depth, int32_t stencil);

		//Renders the specified geometric primitive, based on indexing into an array of vertices.
		void DrawIndexedPrimitives(
			PrimitiveType primitiveType,
			int32_t baseVertex,
			int32_t minVertexIndex,
			int32_t numVertices,
			int32_t startIndex,
			int32_t primitiveCount);

		//Draws a series of instanced models.
		void DrawInstancedPrimitives(
			PrimitiveType primitiveType,
			int32_t baseVertex, int32_t minVertexIndex,
			int32_t numVertices, int32_t startIndex,
			int32_t primitiveCount, int32_t instanceCount);

		//Renders a sequence of non-indexed geometric primitives of the specified type from the current set of data input streams.
		void DrawPrimitives(
			PrimitiveType primitiveType,
			int32_t startVertex,
			int32_t primitiveCount);

		//Draws primitives.
		// Draws primitives (deduzindo VertexDeclaration via VertexType).
		template <VertexType T>
		void DrawUserPrimitives(
			PrimitiveType primitiveType,
			std::span<const T> vertexData,
			int32_t vertexOffset,
			int32_t primitiveCount) {
			DrawUserPrimitives(primitiveType, vertexData, vertexOffset, primitiveCount, T::GetVertexDeclaration());
		}

		// Draws primitives com VertexDeclaration explícita.
		template <typename T>
		void DrawUserPrimitives(
			PrimitiveType primitiveType,
			std::span<const T> vertexData,
			int32_t vertexOffset,
			int32_t primitiveCount,
			VertexDeclaration const& vertexDeclaration) {
			InternalDrawUserPrimitives(
				primitiveType,
				vertexData.data(),
				vertexData.size(),
				vertexOffset,
				primitiveCount,
				vertexDeclaration);
		}

		// Renders geometric primitives with indexed data specified by the user, 
		// specifying an index buffer as an array of type Int32 or Int16.
		// Draws indexed primitives (deduzindo VertexDeclaration via VertexType).
		template <VertexType T1, class T2>
			requires (std::same_as<T2, int32_t> || std::same_as<T2, int16_t> || std::same_as<T2, uint32_t> || std::same_as<T2, uint16_t>)
		void DrawUserIndexedPrimitives(
			PrimitiveType primitiveType,
			std::span<const T1> vertexData,
			int32_t vertexOffset,
			int32_t numVertices,
			std::span<const T2> indexData,
			int32_t indexOffset,
			int32_t primitiveCount) {
			DrawUserIndexedPrimitives(
				primitiveType, vertexData, vertexOffset, numVertices,
				indexData, indexOffset, primitiveCount, T1::GetVertexDeclaration());
		}

		// Draws indexed primitives com VertexDeclaration explícita.
		template <typename T1, class T2>
			requires (std::same_as<T2, int32_t> || std::same_as<T2, int16_t> || std::same_as<T2, uint32_t> || std::same_as<T2, uint16_t>)
		void DrawUserIndexedPrimitives(
			PrimitiveType primitiveType,
			std::span<const T1> vertexData,
			int32_t vertexOffset,
			int32_t numVertices,
			std::span<const T2> indexData,
			int32_t indexOffset,
			int32_t primitiveCount,
			VertexDeclaration const& vertexDeclaration) {
			InternalDrawUserIndexedPrimitives(
				primitiveType,
				vertexData.data(),
				vertexData.size(),
				vertexOffset,
				numVertices,
				indexData.data(),
				indexData.size(),
				sizeof(T2),
				indexOffset,
				primitiveCount,
				vertexDeclaration);
		}


		//Gets the contents of the back buffer.
		//Usar template<T> ou Color?
		void GetBackBufferData(std::vector<Color>& data);

		//Presents the display with the contents of the next buffer in the sequence of back buffers owned by the GraphicsDevice.
		void Present();

		//Resets the presentation parameters for the current GraphicsDevice.
		void Reset() { Reset(PresentationParameters()); }

		//Resets the presentation parameters for the current GraphicsDevice.
		void Reset(::Xna::PresentationParameters const& presentationParameters);

		//Sets a new render target for this GraphicsDevice. 
		void SetRenderTarget(RenderTarget2D const& renderTarget); //Devemos tomar posse do RenderTarget??
		//Sets a new render target for this GraphicsDevice.
		void SetRenderTarget(RenderTargetCube const& renderTarget, CubeMapFace cubeMapFace);

		//Sets or binds a vertex buffer to the device.
		void SetVertexBuffer(VertexBuffer const& vertexBuffer, uint32_t vertexOffset = 0);	//Devemos tomar posse do VertexBuffer?	

		// Necessário para DrawIndexedPrimitives
		const IndexBuffer& Indices() const;
		void Indices(IndexBuffer const& indexBuffer);

		// Helper interno para SpriteBatch / Shaders saberem a view ativa
		uint16_t CurrentViewId() const;

		void SetActiveProgram(uint16_t programHandle);

		struct Impl;
		GraphicsDevice(std::shared_ptr<Impl> impl) : m_impl(std::move(impl)) {}

		Impl* GetImpl() const noexcept { return m_impl.get(); }

		const std::shared_ptr<Impl> GetSharedImpl() const noexcept { return m_impl; }
	private:
		void InternalDrawUserPrimitives(
			PrimitiveType primitiveType,
			const void* vertexData,
			size_t vertexDataLength,
			int32_t vertexOffset,
			int32_t primitiveCount,
			VertexDeclaration const& vertexDeclaration);

		void InternalDrawUserIndexedPrimitives(
			PrimitiveType primitiveType,
			const void* vertexData,
			size_t vertexDataLength,
			int32_t vertexOffset,
			int32_t numVertices,
			const void* indexData,
			size_t indexDataLength,
			size_t indexElementSize,
			int32_t indexOffset,
			int32_t primitiveCount,
			VertexDeclaration const& vertexDeclaration);

	private:
		std::shared_ptr<Impl> m_impl;
	};
}

//////////////////////////////////////////////////////////////////
// BASIC EFFECT                                                 //
//////////////////////////////////////////////////////////////////
namespace Xna {
	class XNPP_API DirectionalLight {
	public:
		DirectionalLight() = default;

		bool Enabled() const noexcept { return m_enabled; }
		void Enabled(bool value) noexcept { m_enabled = value; }

		Vector3 Direction() const noexcept { return m_direction; }
		void Direction(Vector3 const& value) noexcept { m_direction = value; }

		Vector3 DiffuseColor() const noexcept { return m_diffuseColor; }
		void DiffuseColor(Vector3 const& value) noexcept { m_diffuseColor = value; }

		Vector3 SpecularColor() const noexcept { return m_specularColor; }
		void SpecularColor(Vector3 const& value) noexcept { m_specularColor = value; }

	private:
		bool m_enabled{ false };
		Vector3 m_direction{ Vector3::Down() };
		Vector3 m_diffuseColor{ Vector3::One() };
		Vector3 m_specularColor{ Vector3::Zero() };
	};

	class XNPP_API BasicEffect : public Effect {
	public:
		struct State;

		explicit BasicEffect(GraphicsDevice& graphicsDevice);
		explicit BasicEffect(std::shared_ptr<State> state) noexcept;

		BasicEffect(const BasicEffect& other) = default;
		BasicEffect(BasicEffect&& other) noexcept = default;
		BasicEffect& operator=(const BasicEffect& other) = default;
		BasicEffect& operator=(BasicEffect&& other) noexcept = default;
		~BasicEffect() override = default;

		[[nodiscard]] static std::optional<BasicEffect> TryCast(const Effect& effect) noexcept;

		// --- Matrizes (IEffectMatrices) ---
		const Matrix& World() const noexcept;
		void World(Matrix const& value) noexcept;

		const Matrix& View() const noexcept;
		void View(Matrix const& value) noexcept;

		const Matrix& Projection() const noexcept;
		void Projection(Matrix const& value) noexcept;

		// --- Material & Cor ---
		Vector3 DiffuseColor() const noexcept;
		void DiffuseColor(Vector3 const& value) noexcept;

		Vector3 EmissiveColor() const noexcept;
		void EmissiveColor(Vector3 const& value) noexcept;

		Vector3 SpecularColor() const noexcept;
		void SpecularColor(Vector3 const& value) noexcept;

		float SpecularPower() const noexcept;
		void SpecularPower(float value) noexcept;

		float Alpha() const noexcept;
		void Alpha(float value) noexcept;

		bool VertexColorEnabled() const noexcept;
		void VertexColorEnabled(bool value) noexcept;

		// --- Textura ---
		const Texture2D& Texture() const noexcept;
		void Texture(Texture2D const& value);

		bool TextureEnabled() const noexcept;
		void TextureEnabled(bool value) noexcept;

		// --- Iluminação (IEffectLights) ---
		bool LightingEnabled() const noexcept;
		void LightingEnabled(bool value) noexcept;

		bool PreferPerPixelLighting() const noexcept;
		void PreferPerPixelLighting(bool value) noexcept;

		Vector3 AmbientLightColor() const noexcept;
		void AmbientLightColor(Vector3 const& value) noexcept;

		DirectionalLight& DirectionalLight0() noexcept;
		const DirectionalLight& DirectionalLight0() const noexcept;

		DirectionalLight& DirectionalLight1() noexcept;
		const DirectionalLight& DirectionalLight1() const noexcept;

		DirectionalLight& DirectionalLight2() noexcept;
		const DirectionalLight& DirectionalLight2() const noexcept;

		void EnableDefaultLighting();

		// --- Neblina / Fog (IEffectFog) ---
		bool FogEnabled() const noexcept;
		void FogEnabled(bool value) noexcept;

		float FogStart() const noexcept;
		void FogStart(float value) noexcept;

		float FogEnd() const noexcept;
		void FogEnd(float value) noexcept;

		Vector3 FogColor() const noexcept;
		void FogColor(Vector3 const& value) noexcept;

	private:
		void BindOnApply();
		static void ApplyState(State& state);

	protected:
		void OnApply() override;

	private:
		enum DirtyFlags : uint32_t {
			DirtyNone = 0,
			DirtyWorldViewProj = 1 << 0,
			DirtyWorld = 1 << 1,
			DirtyEyePosition = 1 << 2,
			DirtyMaterialColor = 1 << 3,
			DirtyFog = 1 << 4,
			DirtyFogEnable = 1 << 5,
			DirtyLights = 1 << 6,
			DirtyFlagsAll = 0xFFFFFFFF
		};

		std::shared_ptr<State> m_state;

		friend class BasicEffectReader;
	};
}

//////////////////////////////////////////////////////////////////
// MODEL		                                                //
//////////////////////////////////////////////////////////////////
namespace Xna {
	/*
	Model
		├── Root(ModelBone*)
		├── Bones(ModelBoneCollection) -> Hierarquia de nós(árvore de transformações locais)
		└── Meshes(ModelMeshCollection)
		└── ModelMesh
		├── ParentBone(ModelBone*) -> Ponto de ancoragem da malha no esqueleto
		├── BoundingSphere
		├── Effects(ModelEffectCollection) -> Efeitos únicos usados nesta malha
		└── MeshParts(ModelMeshPartCollection)
		└── ModelMeshPart(Submalha / Material)
		├── VertexBuffer + IndexBuffer(compartilhados ou próprios)
		├── VertexOffset, NumVertices, StartIndex, PrimitiveCount
		└── Effect(Effect) -> Geralmente BasicEffect ou SkinnedEffect
	*/

	class Model;
	class ModelBone;
	class ModelMesh;
	class ModelMeshPart;

	using ModelBoneCollection = std::vector<ModelBone>;
	using ModelMeshCollection = std::vector<ModelMesh>;
	using ModelMeshPartCollection = std::vector<ModelMeshPart>;
	using ModelEffectCollection = std::vector<Effect>;

	// =========================================================================
	// MODEL BONE
	// =========================================================================
	class XNPP_API ModelBone final {
	public:
		struct Impl;

		ModelBone() = default;
		explicit ModelBone(std::shared_ptr<Impl> impl) noexcept : m_impl(std::move(impl)) {}

		[[nodiscard]] const std::string& Name() const;
		[[nodiscard]] int32_t Index() const noexcept;

		[[nodiscard]] const Matrix& Transform() const noexcept;
		void Transform(Matrix const& value) noexcept;

		[[nodiscard]] ModelBone Parent() const noexcept;
		[[nodiscard]] const std::vector<ModelBone>& Children() const noexcept;

		[[nodiscard]] bool IsValid() const noexcept { return m_impl != nullptr; }
		[[nodiscard]] std::shared_ptr<Impl> GetImpl() const noexcept { return m_impl; }

		explicit operator bool() const noexcept { return m_impl != nullptr; }

	private:
		std::shared_ptr<Impl> m_impl;
	};

	// =========================================================================
	// MODEL MESH PART
	// =========================================================================
	class XNPP_API ModelMeshPart final {
	public:
		struct Impl;

		ModelMeshPart() = default;
		explicit ModelMeshPart(std::shared_ptr<Impl> impl) noexcept : m_impl(std::move(impl)) {}

		[[nodiscard]] int32_t VertexOffset() const noexcept;
		[[nodiscard]] int32_t NumVertices() const noexcept;
		[[nodiscard]] int32_t StartIndex() const noexcept;
		[[nodiscard]] int32_t PrimitiveCount() const noexcept;

		[[nodiscard]] const Xna::VertexBuffer& VertexBuffer() const noexcept;
		[[nodiscard]] const Xna::IndexBuffer& IndexBuffer() const noexcept;

		[[nodiscard]] Xna::Effect& Effect() const noexcept;
		void Effect(Xna::Effect const& effect);

		[[nodiscard]] std::any& Tag() noexcept;
		[[nodiscard]] const std::any& Tag() const noexcept;

		[[nodiscard]] bool IsValid() const noexcept { return m_impl != nullptr; }
		[[nodiscard]] std::shared_ptr<Impl> GetImpl() const noexcept { return m_impl; }

		explicit operator bool() const noexcept { return m_impl != nullptr; }

	private:
		std::shared_ptr<Impl> m_impl;
	};

	// =========================================================================
	// MODEL MESH
	// =========================================================================
	class XNPP_API ModelMesh final {
	public:
		struct Impl;

		ModelMesh() = default;
		explicit ModelMesh(std::shared_ptr<Impl> impl) noexcept : m_impl(std::move(impl)) {}

		[[nodiscard]] const std::string& Name() const;
		[[nodiscard]] ModelBone ParentBone() const noexcept;
		[[nodiscard]] const Xna::BoundingSphere& BoundingSphere() const noexcept;

		[[nodiscard]] ModelMeshPartCollection& MeshParts() const noexcept;
		[[nodiscard]] ModelEffectCollection& Effects() const noexcept;

		[[nodiscard]] std::any& Tag() noexcept;
		[[nodiscard]] const std::any& Tag() const noexcept;

		void Draw() const;

		[[nodiscard]] bool IsValid() const noexcept { return m_impl != nullptr; }
		[[nodiscard]] std::shared_ptr<Impl> GetImpl() const noexcept { return m_impl; }

		explicit operator bool() const noexcept { return m_impl != nullptr; }

	private:
		std::shared_ptr<Impl> m_impl;
	};

	// =========================================================================
	// MODEL
	// =========================================================================
	class XNPP_API Model final {
	public:
		struct Impl;

		Model() = default;
		Model(std::nullptr_t) noexcept {}
		explicit Model(std::shared_ptr<Impl> impl) noexcept : m_impl(std::move(impl)) {}

		[[nodiscard]] ModelBone Root() const noexcept;
		[[nodiscard]] ModelBoneCollection& Bones() const noexcept;
		[[nodiscard]] ModelMeshCollection& Meshes() const noexcept;

		[[nodiscard]] std::any& Tag() noexcept;
		[[nodiscard]] const std::any& Tag() const noexcept;

		void CopyAbsoluteBoneTransformsTo(std::span<Matrix> destinationBoneTransforms) const;
		void CopyBoneTransformsFrom(std::span<const Matrix> sourceBoneTransforms);
		void CopyBoneTransformsTo(std::span<Matrix> destinationBoneTransforms) const;

		void Draw(Matrix const& world, Matrix const& view, Matrix const& projection) const;

		[[nodiscard]] bool IsDisposed() const noexcept { return m_impl == nullptr; }
		[[nodiscard]] std::shared_ptr<Impl> GetImpl() const noexcept { return m_impl; }

		explicit operator bool() const noexcept { return m_impl != nullptr; }

	private:
		std::shared_ptr<Impl> m_impl;
	};
}

//////////////////////////////////////////////////////////////////
// EFFECT MATERIAL (BILLBOARD EFFECT)                           //
//////////////////////////////////////////////////////////////////
namespace Xna {
	class XNPP_API EffectMaterial : public Effect {
	public:
		struct State;

		explicit EffectMaterial(GraphicsDevice& graphicsDevice, std::string effectName,
			std::span<const uint8_t> vertexShaderCode,
			std::span<const uint8_t> fragmentShaderCode);
		explicit EffectMaterial(std::shared_ptr<State> state) noexcept;

		// Construtor leve para quando o shader ainda não foi vinculado no Reader
		explicit EffectMaterial(GraphicsDevice& graphicsDevice, std::string effectName);

		[[nodiscard]] static std::optional<EffectMaterial> TryCast(const Effect& effect) noexcept;

		const std::string& EffectName() const noexcept;

		const Texture2D& Texture() const noexcept;
		void Texture(Texture2D const& value);

		float BillboardWidth() const noexcept;
		void BillboardWidth(float value) noexcept;

		float BillboardHeight() const noexcept;
		void BillboardHeight(float value) noexcept;

		float WindAmount() const noexcept;
		void WindAmount(float value) noexcept;

	private:
		void BindOnApply();
		static void ApplyState(State& state);

	private:
		std::shared_ptr<State> m_state;
		friend class EffectMaterialReader;
	};
}

//////////////////////////////////////////////////////////////////
// SKINNED EFFECT                                               //
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct XNPP_API Keyframe final {
		int32_t Bone{ 0 };
		int64_t TimeTicks{ 0 };
		Matrix Transform{ Matrix::Identity() };

		Keyframe() = default;
		Keyframe(int32_t bone, int64_t timeTicks, Matrix const& transform) noexcept
			: Bone(bone), TimeTicks(timeTicks), Transform(transform) {}
	};

	struct XNPP_API AnimationClip final {
		int64_t DurationTicks{ 0 };
		std::vector<Keyframe> Keyframes;

		AnimationClip() = default;
		AnimationClip(int64_t durationTicks, std::vector<Keyframe> keyframes)
			: DurationTicks(durationTicks), Keyframes(std::move(keyframes)) {}
	};

	struct XNPP_API SkinningData final {
		std::map<std::string, AnimationClip> AnimationClips;
		std::vector<Matrix> BindPose;
		std::vector<Matrix> InverseBindPose;
		std::vector<int32_t> SkeletonHierarchy;

		SkinningData() = default;
		SkinningData(
			std::map<std::string, AnimationClip> animationClips,
			std::vector<Matrix> bindPose,
			std::vector<Matrix> inverseBindPose,
			std::vector<int32_t> skeletonHierarchy)
			: AnimationClips(std::move(animationClips))
			, BindPose(std::move(bindPose))
			, InverseBindPose(std::move(inverseBindPose))
			, SkeletonHierarchy(std::move(skeletonHierarchy)) {}
	};

	class XNPP_API SkinnedEffect : public Effect {
	public:
		static constexpr int32_t MaxBones = 72;

		struct State;

		explicit SkinnedEffect(GraphicsDevice& graphicsDevice);
		explicit SkinnedEffect(std::shared_ptr<State> state) noexcept;

		SkinnedEffect(const SkinnedEffect& other) = default;
		SkinnedEffect(SkinnedEffect&& other) noexcept = default;
		SkinnedEffect& operator=(const SkinnedEffect& other) = default;
		SkinnedEffect& operator=(SkinnedEffect&& other) noexcept = default;
		~SkinnedEffect() override = default;

		[[nodiscard]] static std::optional<SkinnedEffect> TryCast(const Effect& effect) noexcept;

		// --- Ossos (SkinnedEffect) ---
		int32_t WeightsPerVertex() const noexcept;
		void WeightsPerVertex(int32_t value) noexcept;

		void SetBoneTransforms(std::span<const Matrix> boneTransforms);
		std::vector<Matrix> GetBoneTransforms(size_t count) const;

		// --- Matrizes (IEffectMatrices) ---
		const Matrix& World() const noexcept;
		void World(Matrix const& value) noexcept;

		const Matrix& View() const noexcept;
		void View(Matrix const& value) noexcept;

		const Matrix& Projection() const noexcept;
		void Projection(Matrix const& value) noexcept;

		// --- Material & Cor ---
		Vector3 DiffuseColor() const noexcept;
		void DiffuseColor(Vector3 const& value) noexcept;

		Vector3 EmissiveColor() const noexcept;
		void EmissiveColor(Vector3 const& value) noexcept;

		Vector3 SpecularColor() const noexcept;
		void SpecularColor(Vector3 const& value) noexcept;

		float SpecularPower() const noexcept;
		void SpecularPower(float value) noexcept;

		float Alpha() const noexcept;
		void Alpha(float value) noexcept;

		// --- Textura ---
		const Texture2D& Texture() const noexcept;
		void Texture(Texture2D const& value);

		// --- Iluminação (IEffectLights) ---
		Vector3 AmbientLightColor() const noexcept;
		void AmbientLightColor(Vector3 const& value) noexcept;

		DirectionalLight& DirectionalLight0() noexcept;
		const DirectionalLight& DirectionalLight0() const noexcept;

		DirectionalLight& DirectionalLight1() noexcept;
		const DirectionalLight& DirectionalLight1() const noexcept;

		DirectionalLight& DirectionalLight2() noexcept;
		const DirectionalLight& DirectionalLight2() const noexcept;

		void EnableDefaultLighting();

		// --- Fog (IEffectFog) ---
		bool FogEnabled() const noexcept;
		void FogEnabled(bool value) noexcept;

		float FogStart() const noexcept;
		void FogStart(float value) noexcept;

		float FogEnd() const noexcept;
		void FogEnd(float value) noexcept;

		Vector3 FogColor() const noexcept;
		void FogColor(Vector3 const& value) noexcept;

	private:
		void BindOnApply();
		static void ApplyState(State& state);

	protected:
		void OnApply() override;

	private:
		enum DirtyFlags : uint32_t {
			DirtyNone = 0,
			DirtyWorldViewProj = 1 << 0,
			DirtyWorld = 1 << 1,
			DirtyMaterialColor = 1 << 2,
			DirtyLights = 1 << 3,
			DirtyBones = 1 << 4,
			DirtyFog = 1 << 5,
			DirtyFogEnable = 1 << 6,
			DirtyFlagsAll = 0xFFFFFFFF
		};

		std::shared_ptr<State> m_state;

		friend class SkinnedEffectReader;
	};
}

//////////////////////////////////////////////////////////////////
// MODEL ANIMATION                                              //
//////////////////////////////////////////////////////////////////
namespace Xna {
	class XNPP_API AnimationPlayer final {
	public:
		explicit AnimationPlayer(const SkinningData& skinningData);

		void StartClip(const AnimationClip& clip);

		void Update(int64_t timeTicks, bool relativeToCurrentTime, Matrix const& rootTransform);
		void UpdateBoneTransforms(int64_t timeTicks, bool relativeToCurrentTime);
		void UpdateWorldTransforms(Matrix const& rootTransform);
		void UpdateSkinTransforms();

		[[nodiscard]] std::span<const Matrix> GetBoneTransforms() const noexcept { return m_boneTransforms; }
		[[nodiscard]] std::span<const Matrix> GetWorldTransforms() const noexcept { return m_worldTransforms; }
		[[nodiscard]] std::span<const Matrix> GetSkinTransforms() const noexcept { return m_skinTransforms; }

		[[nodiscard]] const AnimationClip* CurrentClip() const noexcept { return m_currentClipValue; }
		[[nodiscard]] int64_t CurrentTimeTicks() const noexcept { return m_currentTimeTicks; }

		[[nodiscard]] bool InterpolationEnabled() const noexcept { return m_interpolationEnabled; }
		void InterpolationEnabled(bool value) noexcept { m_interpolationEnabled = value; }

	private:
		const SkinningData& m_skinningDataValue;

		const AnimationClip* m_currentClipValue{ nullptr };
		int64_t m_currentTimeTicks{ 0 };
		bool m_interpolationEnabled{ true };

		// Índices dos keyframes (em clip.Keyframes) agrupados por osso
		std::vector<std::vector<size_t>> m_boneKeyframes;
		// Cursor atual dentro de m_boneKeyframes[boneIndex]
		std::vector<size_t> m_boneCursors;

		std::vector<Matrix> m_boneTransforms;
		std::vector<Matrix> m_worldTransforms;
		std::vector<Matrix> m_skinTransforms;
	};
}