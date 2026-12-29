#include "DefaultReaders.hpp"
#include "Xna/Internal/App.hpp"
#include "MaAudioEngine.hpp"
#include <Xna/Framework/Input/Input.hpp>

namespace Xna {
	void App::InitSubSystems() {
		auto instance = MaAudioEngine::GetInstance();
		instance->Initialize();

		MediaPlayer::Initialize();
		Keyboard::Initialize();
		Mouse::Initialize();
		GamePad::Initialize();		
		
		XNPP_ENGINE_TRACE("Subsistemas inicializados.");
	}

	void App::ShutdownSubSystems() {
		GamePad::Shutdown();		
		Mouse::Shutdown();		
		Keyboard::Shutdown();
		MediaPlayer::Shutdown();

		auto instance = MaAudioEngine::GetInstance();
		instance->Shutdown();

		XNPP_ENGINE_TRACE("Subsistemas desligados");
	}

	TypeRegistry<ContentTypeReader>& App::GetContentTypeReaderActivator() {
		static TypeRegistry<ContentTypeReader> ContentTypeReaderActivator1;
		return ContentTypeReaderActivator1;
	}

	void App::RegisterContentTypeReaders() {
		auto& activator = GetContentTypeReaderActivator();

		activator.Add(ArrayReader<bool>());
		activator.Add(ArrayReader<char>());
		activator.Add(ArrayReader<char32_t>());
		activator.Add(ArrayReader<int8_t>());
		activator.Add(ArrayReader<int16_t>());
		activator.Add(ArrayReader<int32_t>());
		activator.Add(ArrayReader<int64_t>());
		activator.Add(ArrayReader<uint64_t>());
		activator.Add(ArrayReader<uint32_t>());
		activator.Add(ArrayReader<uint16_t>());
		activator.Add(ArrayReader<uint8_t>());
		activator.Add(ArrayReader<float>());
		activator.Add(ArrayReader<double>());
		activator.Add(DictionaryReader<int, int>());
		activator.Add(NullableReader<int>());

		activator.Add(BooleanReader(), "BooleanReader");
		activator.Add(BoundingBoxReader(), "BoundingBoxReader");
		activator.Add(BoundingSphereReader(), "BoundingSphereReader");
		activator.Add(ByteReader(), "ByteReader");
		activator.Add(SByteReader(), "SByteReader");
		activator.Add(CharReader(), "CharReader");
		activator.Add(ColorReader(), "ColorReader");
		activator.Add(CurveReader(), "CurveReader");
		activator.Add(DoubleReader(), "DoubleReader");
		activator.Add(SingleReader(), "SingleReader");
		activator.Add(Int16Reader(), "Int16Reader");
		activator.Add(Int32Reader(), "Int32Reader");
		activator.Add(Int64Reader(), "Int64Reader");
		activator.Add(UInt16Reader(), "UInt16Reader");
		activator.Add(UInt32Reader(), "UInt32Reader");
		activator.Add(UInt64Reader(), "UInt64Reader");
		activator.Add(MatrixReader(), "MatrixReader");
		activator.Add(ObjectReader(), "ObjectReader");
		activator.Add(PlaneReader(), "PlaneReader");
		activator.Add(PointReader(), "PointReader");
		activator.Add(QuaternionReader(), "QuaternionReader");
		activator.Add(RayReader(), "RayReader");
		activator.Add(RectangleReader(), "RectangleReader");
		activator.Add(StringReader(), "StringReader");
		activator.Add(TimeSpanReader(), "TimeSpanReader");
		activator.Add(Vector2Reader(), "Vector2Reader");
		activator.Add(Vector3Reader(), "Vector3Reader");
		activator.Add(Vector4Reader(), "Vector4Reader");
		activator.Add(Texture2DReader(), "Texture2DReader");
		activator.Add(SoundEffectReader(), "SoundEffectReader");
		activator.Add(SongReader(), "SongReader");
		activator.Add(SpriteFontReader(), "SpriteFontReader");
		activator.Add(ModelReader(), "ModelReader");
		activator.Add(VertexDeclarationReader(), "VertexDeclarationReader");
		activator.Add(VertexBufferReader(), "VertexBufferReader");
		activator.Add(IndexBufferReader(), "IndexBufferReader");
		activator.Add(BasicEffectReader(), "BasicEffectReader");
		activator.Add(EffectMaterialReader(), "EffectMaterialReader");
		activator.Add(SkinnedEffectReader(), "SkinnedEffectReader");
		activator.Add(SkinningDataReader(), "SkinningDataReader");
		activator.Add(ListReader<bool>(), "ListReader<bool>");
		activator.Add(ListReader<char>(), "ListReader<char>");
		activator.Add(ListReader<float>(), "ListReader<float>");
		activator.Add(ListReader<double>(), "ListReader<double>");
		activator.Add(ListReader<char32_t>(), "ListReader<char32_t>");
		activator.Add(ListReader<int8_t>(), "ListReader<int8_t>");
		activator.Add(ListReader<int16_t>(), "ListReader<int16_t>");
		activator.Add(ListReader<int32_t>(), "ListReader<int32_t>");
		activator.Add(ListReader<int64_t>(), "ListReader<int64_t>");
		activator.Add(ListReader<uint8_t>(), "ListReader<uint8_t>");
		activator.Add(ListReader<uint16_t>(), "ListReader<uint16_t>");
		activator.Add(ListReader<uint32_t>(), "ListReader<uint32_t>");
		activator.Add(ListReader<uint64_t>(), "ListReader<uint64_t>");
		activator.Add(ListReader<Rectangle>(), "ListReader<Rectangle>");
		activator.Add(ListReader<Vector2>(), "ListReader<Vector2>");
		activator.Add(ListReader<Vector3>(), "ListReader<Vector3>");
		activator.Add(ListReader<Vector4>(), "ListReader<Vector4>");
		activator.Add(ListReader<Matrix>(), "ListReader<Matrix>");
		activator.Add(ListReader<Quaternion>(), "ListReader<Quaternion>");

		XNPP_ENGINE_TRACE("Content type readers registrados.");
	}
}